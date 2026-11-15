#include "Nectarine/Pch.h"

#include "MeshLoader.h"
#include "World.h"
#include "Assets/Shaders/SharedWithShaders.h"

#include "Nectarine/Core/FileSystem.h"
#include "Nectarine/RHI/Device.h"
#include "Nectarine/RHI/Buffer.h"

#include "tiny_obj_loader.h"
#include "meshoptimizer.h"

struct MeshData
{
    std::vector<Vector3> PositionsStream;
    std::vector<Vector3> NormalsStream;
    std::vector<Vector2> UVsStream;
    std::vector<uint32_t> Indices;

    std::vector<SharedWithShaders::Meshlet> Meshlets;
    std::vector<uint32_t> MeshletVertices;
    std::vector<SharedWithShaders::Meshlet::Triangle> MeshletTriangles;
};

MeshLoader::MeshLoader(Device* inDevice, World& inWorld)
	: mDevice(inDevice), mWorld(inWorld) {}

bool MeshLoader::Load(const char* inFilePath)
{
	std::string_view extension = GetExtension(inFilePath);
	if (extension == "obj")
	{
		return LoadObj(inFilePath);
	}

	return false;
}

static void OptimizeMeshDataAndBuildMeshlets(MeshData& inMeshData)
{
    std::vector<uint32_t>& indices = inMeshData.Indices;
    const size_t VertexCount = inMeshData.PositionsStream.size();

    meshopt_optimizeVertexCache(indices.data(), indices.data(), indices.size(), VertexCount);
    meshopt_optimizeOverdraw(indices.data(), indices.data(), indices.size(), 
        &inMeshData.PositionsStream[0].x, VertexCount, sizeof(Vector3), 1.05f);

    std::vector<uint32_t> remap(VertexCount);
    meshopt_optimizeVertexFetchRemap(&remap[0], inMeshData.Indices.data(), inMeshData.Indices.size(), VertexCount);
    meshopt_remapIndexBuffer(indices.data(), inMeshData.Indices.data(), inMeshData.Indices.size(), remap.data());
    meshopt_remapVertexBuffer(inMeshData.PositionsStream.data(), inMeshData.PositionsStream.data(), VertexCount, sizeof(Vector3), remap.data());
    meshopt_remapVertexBuffer(inMeshData.NormalsStream.data(), inMeshData.NormalsStream.data(), VertexCount, sizeof(Vector3), remap.data());
    meshopt_remapVertexBuffer(inMeshData.UVsStream.data(), inMeshData.UVsStream.data(), VertexCount, sizeof(Vector2), remap.data());

    const size_t MaxVertices = 64;
    const size_t MaxTriangles = 126;
    const size_t MaxMeshlets = meshopt_buildMeshletsBound(indices.size(), MaxVertices, MaxTriangles);

    inMeshData.Meshlets.resize(MaxMeshlets);
    inMeshData.MeshletVertices.resize(MaxMeshlets * MaxVertices);

    std::vector<meshopt_Meshlet> meshlets(MaxMeshlets);
    std::vector<unsigned char> meshlet_triangles(MaxMeshlets * MaxTriangles * 3);

    size_t meshlet_count = meshopt_buildMeshlets(meshlets.data(), inMeshData.MeshletVertices.data(), meshlet_triangles.data(), 
        indices.data(), indices.size(), &inMeshData.PositionsStream[0].x, inMeshData.PositionsStream.size(), sizeof(Vector3), MaxVertices, MaxTriangles, 0.0f);

    // Trimming
    const meshopt_Meshlet& last = meshlets[meshlet_count - 1];
    meshlet_triangles.resize(last.triangle_offset + last.triangle_count * 3);
    meshlets.resize(meshlet_count);

    inMeshData.Meshlets.resize(meshlet_count);
    inMeshData.MeshletVertices.resize(last.vertex_offset + last.vertex_count);
    inMeshData.MeshletTriangles.resize(meshlet_triangles.size() / 3);

    uint32_t global_triangle_offset = 0;
    for (size_t i = 0; i < meshlet_count; i++)
    {
        const meshopt_Meshlet& meshlet = meshlets[i];

        unsigned char* source_triangles = meshlet_triangles.data() + meshlet.triangle_offset;
        meshopt_optimizeMeshlet(&inMeshData.MeshletVertices[meshlet.vertex_offset], source_triangles, meshlet.triangle_count, meshlet.vertex_count);

        for (uint32_t triangle_idx = 0; triangle_idx < meshlet.triangle_count; triangle_idx++)
        {
            auto& triangle = inMeshData.MeshletTriangles[global_triangle_offset + triangle_idx];
            triangle.V0 = *source_triangles++;
            triangle.V1 = *source_triangles++;
            triangle.V2 = *source_triangles++;
        }

        SharedWithShaders::Meshlet& out_meshlet = inMeshData.Meshlets[i];
        out_meshlet.TriangleCount = meshlet.triangle_count;
        out_meshlet.TriangleOffset = global_triangle_offset;
        out_meshlet.VertexCount = meshlet.vertex_count;
        out_meshlet.VertexOffset = meshlet.vertex_offset;

        global_triangle_offset += meshlet.triangle_count;
    }

    if (inMeshData.MeshletTriangles.size() != global_triangle_offset)
        inMeshData.MeshletTriangles.resize(global_triangle_offset);
}

static void UploadMesh(Device* inDevice, const MeshData& inMeshData, Mesh& outMesh)
{
    constexpr uint64_t BufferAlignment = 16;
    uint64_t buffer_size = 0;

    using VertexPositionStream = Vector3;
    using VertexNormalStream = Vector3;
    using VertexUVStream = Vector2;

    buffer_size += Math::AlignUp<uint64_t>(inMeshData.Indices.size() * sizeof(uint32_t), BufferAlignment);
    buffer_size += Math::AlignUp<uint64_t>(inMeshData.PositionsStream.size() * sizeof(VertexPositionStream), BufferAlignment);
    buffer_size += Math::AlignUp<uint64_t>(inMeshData.NormalsStream.size() * sizeof(VertexNormalStream), BufferAlignment);
    buffer_size += Math::AlignUp<uint64_t>(inMeshData.UVsStream.size() * sizeof(VertexUVStream), BufferAlignment);
    buffer_size += Math::AlignUp<uint64_t>(inMeshData.Meshlets.size() * sizeof(SharedWithShaders::Meshlet), BufferAlignment);
    buffer_size += Math::AlignUp<uint64_t>(inMeshData.MeshletVertices.size() * sizeof(uint32_t), BufferAlignment);
    buffer_size += Math::AlignUp<uint64_t>(inMeshData.MeshletTriangles.size() * sizeof(SharedWithShaders::Meshlet::Triangle), BufferAlignment);

    Ref<Buffer> geometry_buffer = inDevice->CreateBuffer(
        BufferSettings{ .Size = buffer_size, .ElementSize = (uint32_t)buffer_size,
        .Flags = EBufferFlags::ShaderResource | EBufferFlags::Raw }, "Geometry Buffer");

    RingBufferAllocation allocation = inDevice->GetUploadRingBuffer()->Allocate(buffer_size);
    uint8_t* mapped_memory = (uint8_t*)allocation.MappedMemory;
    uint64_t data_offset = 0;

    auto CopyMeshData = [mapped_memory, &data_offset](const void* inSource, size_t inSize)
        {
            memcpy(mapped_memory + data_offset, inSource, inSize);
            data_offset = Math::AlignUp(data_offset + inSize, BufferAlignment);
        };

    {
        outMesh.PositionsStream = VertexBufferView(geometry_buffer->GetGPUAddress() + data_offset,
            (uint32_t)inMeshData.PositionsStream.size(), sizeof(VertexPositionStream), data_offset);
        VertexPositionStream* stream = (VertexPositionStream*)(mapped_memory + data_offset);
        for (const Vector3& position : inMeshData.PositionsStream)
            *stream++ = position;

        data_offset = Math::AlignUp(data_offset + inMeshData.PositionsStream.size() * sizeof(VertexPositionStream), BufferAlignment);
    }

    {
        outMesh.NormalsStream = VertexBufferView(geometry_buffer->GetGPUAddress() + data_offset,
            (uint32_t)inMeshData.NormalsStream.size(), sizeof(VertexNormalStream), data_offset);
        VertexNormalStream* stream = (VertexNormalStream*)(mapped_memory + data_offset);
        for (const Vector3& normal : inMeshData.NormalsStream)
            *stream++ = normal;

        data_offset = Math::AlignUp(data_offset + inMeshData.NormalsStream.size() * sizeof(VertexNormalStream), BufferAlignment);
    }

    {
        outMesh.UVsStream = VertexBufferView(geometry_buffer->GetGPUAddress() + data_offset,
            (uint32_t)inMeshData.UVsStream.size(), sizeof(VertexUVStream), data_offset);
        VertexUVStream* stream = (VertexUVStream*)(mapped_memory + data_offset);
        for (const Vector2& uv : inMeshData.UVsStream)
            *stream++ = uv;

        data_offset = Math::AlignUp(data_offset + inMeshData.UVsStream.size() * sizeof(VertexUVStream), BufferAlignment);
    }

    {
        outMesh.Indices = IndexBufferView(geometry_buffer->GetGPUAddress() + data_offset,
            (uint32_t)inMeshData.Indices.size(), DXGI_FORMAT_R32_UINT, data_offset);
        uint32_t* stream = (uint32_t*)(mapped_memory + data_offset);
        for (uint32_t index : inMeshData.Indices)
            *stream++ = index;

        data_offset = Math::AlignUp(data_offset + inMeshData.Indices.size() * sizeof(uint32_t), BufferAlignment);
    }

    outMesh.MeshletsLocation = (uint32_t)data_offset;
    CopyMeshData(inMeshData.Meshlets.data(), inMeshData.Meshlets.size() * sizeof(SharedWithShaders::Meshlet));

    outMesh.MeshletVerticesLocation = (uint32_t)data_offset;
    CopyMeshData(inMeshData.MeshletVertices.data(), inMeshData.MeshletVertices.size() * sizeof(uint32_t));

    outMesh.MeshletTrianglesLocation = (uint32_t)data_offset;
    CopyMeshData(inMeshData.MeshletTriangles.data(), inMeshData.MeshletTriangles.size() * sizeof(SharedWithShaders::Meshlet::Triangle));

    outMesh.NumMeshlets = (uint32_t)inMeshData.Meshlets.size();

    outMesh.Buffer = geometry_buffer;
    allocation.Context->CopyBuffer(geometry_buffer, 0, allocation.Resource, allocation.ResourceOffset, buffer_size);
    inDevice->GetUploadRingBuffer()->SubmitUpload(allocation);
}

struct VertexKey
{
    int Position;
    int Normal;
    int UV;

    bool operator==(const VertexKey& inOther) const
    {
        return Position == inOther.Position &&
            Normal == inOther.Normal &&
            UV == inOther.UV;
    }
};

struct VertexKeyHash
{
    size_t operator()(const VertexKey& inKey) const noexcept
    {
        size_t h1 = std::hash<int>{}(inKey.Position);
        size_t h2 = std::hash<int>{}(inKey.Normal);
        size_t h3 = std::hash<int>{}(inKey.UV);

        return h1 ^ (h2 << 1) ^ (h3 << 2);
    }
};

bool MeshLoader::LoadObj(const char* inFilePath)
{
	tinyobj::ObjReader reader;
	if (!reader.ParseFromFile(inFilePath))
	{
		if (!reader.Error().empty())
		{
			NCR_ERROR("TinyObjReader: {}", reader.Error());
		}
		NCR_ASSERT(false);
		exit(1);
	}

	if (!reader.Warning().empty())
	{
		NCR_WARNING("TinyObjReader: {}", reader.Warning());
	}

    // Improve how we load meshes from tiny obj (e.g. loading more complex meshes)
    // Create meshlets with meshoptimizer
    // Pack vertex data
    // -> Mesh shaders
    // Load materials and textures

    const tinyobj::attrib_t& attrib = reader.GetAttrib();
    const std::vector<tinyobj::shape_t>& shapes = reader.GetShapes();
    // const std::vector<tinyobj::material_t>& materials = reader.GetMaterials();

	std::vector<MeshData> mesh_datas;
    mesh_datas.reserve(shapes.size());
    std::unordered_map<VertexKey, uint32_t, VertexKeyHash> vertexMap;

    // Loop over shapes
    for (const tinyobj::shape_t& shape : shapes)
    {
        //==== DONT FORGET ABOUT THE WORLD
        MeshData& mesh_data = mesh_datas.emplace_back();

        // Loop over faces
        for (const tinyobj::index_t& idx : shape.mesh.indices)
        {
            VertexKey key(idx.vertex_index, idx.normal_index, idx.texcoord_index);

            auto it = vertexMap.find(key);
            if (it != vertexMap.end())
            {
                mesh_data.Indices.push_back(it->second);
                continue;
            }

            uint32_t new_index = static_cast<uint32_t>(mesh_data.PositionsStream.size());
            mesh_data.Indices.push_back(new_index);

            vertexMap[key] = new_index;

            // Position
            {
                int i = idx.vertex_index * 3;
                mesh_data.PositionsStream.emplace_back(attrib.vertices[i + 0], attrib.vertices[i + 1], attrib.vertices[i + 2]);
            }

            // Normal
            if (idx.normal_index >= 0)
            {
                int i = idx.normal_index * 3;
                mesh_data.NormalsStream.emplace_back(attrib.normals[i + 0], attrib.normals[i + 1], attrib.normals[i + 2]);
            }

            // UV
            if (idx.texcoord_index >= 0)
            {
                int i = idx.texcoord_index * 2;
                mesh_data.UVsStream.emplace_back(attrib.texcoords[i + 0], attrib.texcoords[i + 1]);
            }
        }

        OptimizeMeshDataAndBuildMeshlets(mesh_data);
    }

    mWorld.Meshes.resize(1);
    for (const MeshData& mesh_data : mesh_datas)
        UploadMesh(mDevice, mesh_data, mWorld.Meshes[0]);
}
