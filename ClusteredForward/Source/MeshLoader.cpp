#include "Nectarine/Pch.h"

#include "MeshLoader.h"
#include "World.h"

#include "Nectarine/Core/FileSystem.h"
#include "Nectarine/RHI/Device.h"
#include "Nectarine/RHI/Buffer.h"

#include "tiny_obj_loader.h"
#include <functional>

struct MeshData
{
    std::vector<Vector3> PositionsStream;
    std::vector<Vector3> NormalsStream;
    std::vector<Vector2> UVsStream;
    std::vector<uint32_t> Indices;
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

    Ref<Buffer> geometry_buffer = inDevice->CreateBuffer(
        BufferSettings{ .Size = buffer_size, .ElementSize = (uint32_t)buffer_size,
        .Flags = EBufferFlags::ShaderResource | EBufferFlags::Raw }, "Geometry Buffer");

    RingBufferAllocation allocation = inDevice->GetUploadRingBuffer()->Allocate(buffer_size);
    uint8_t* mapped_memory = (uint8_t*)allocation.MappedMemory;

    uint64_t data_offset = 0;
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

            uint32_t new_index = static_cast<uint32_t>(mesh_data.PositionsStream.size());
            mesh_data.Indices.push_back(new_index);

            vertexMap[key] = new_index;
        }
    }

    mWorld.Meshes.resize(1);
    for (const MeshData& mesh_data : mesh_datas)
        UploadMesh(mDevice, mesh_data, mWorld.Meshes[0]);
}
