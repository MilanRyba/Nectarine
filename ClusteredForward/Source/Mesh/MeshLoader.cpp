#include "Nectarine/Pch.h"

#include "MeshLoader.h"
#include "Mesh.h"

#include "Source/World.h"

#include "Nectarine/Core/FileSystem.h"
#include "Nectarine/RHI/Device.h"
#include "Nectarine/RHI/Buffer.h"

#include "Assets/Shaders/SharedWithShaders.h"

#include "meshoptimizer.h"
#include "tiny_obj_loader.h"
#include "cgltf.h"

MeshLoader::MeshLoader(Device* inDevice, World& inWorld)
	: mDevice(inDevice), mWorld(inWorld) {}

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

bool MeshLoader::Load(const char* inFilePath)
{
	std::string_view extension = Path::GetExtension(inFilePath);
    std::vector<MeshData> mesh_datas;
	if (extension == "obj")
	{
		return LoadObj(inFilePath);
	}
    else
    {
        return LoadGltf(inFilePath);
    }

	return false;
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
    // Pack vertex data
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
        mWorld.Meshes.emplace_back();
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

        vertexMap.clear();

        OptimizeMeshDataAndBuildMeshlets(mesh_data);
    }

    for (size_t i = 0; i < mesh_datas.size(); i++)
        UploadMesh(mDevice, mesh_datas[i], mWorld.Meshes[i]);
}

bool MeshLoader::LoadGltf(const char* inFilePath)
{
    cgltf_options options = {};
    cgltf_data* data = nullptr;
    cgltf_result result = cgltf_parse_file(&options, inFilePath, &data);
    if (result != cgltf_result_success)
    {
        NCR_ERROR("GLTF - Failed to load '{}'", inFilePath);
        NCR_ASSERT(false);
    }

    result = cgltf_load_buffers(&options, data, inFilePath);
    if (result != cgltf_result_success)
    {
        NCR_ERROR("GLTF - Failed to load buffers '{}'", inFilePath);
        NCR_ASSERT(false);
    }

    std::unordered_map<const cgltf_texture*, Texture*> gltfTex_to_texture;
    std::unordered_map<const cgltf_material*, uint32_t> material_to_index;
    material_to_index[nullptr] = 0; // When missing material use a default one
    std::unordered_map<const cgltf_primitive*, uint32_t> mesh_to_index;

    for (size_t i = 0; i < data->materials_count; i++)
    {
        const cgltf_material& gltf_material = data->materials[i];

        material_to_index[&gltf_material] = mWorld.Materials.size();
        Material& material = mWorld.Materials.emplace_back();

        auto GetTexture = [&gltfTex_to_texture, inFilePath, this](const cgltf_texture_view& inTexture, bool inSRGB) -> Texture*
            {
                if (inTexture.texture == nullptr)
                    return nullptr;

                auto it = gltfTex_to_texture.find(inTexture.texture);
                if (it != gltfTex_to_texture.end())
                    return it->second;

                const char* name = inTexture.texture->image->uri;
                Ref<Texture> texture = mDevice->CreateTextureFromFile(Path::Combine(Path::GetDirectory(inFilePath), name).c_str(), name, inSRGB);
                if (texture == nullptr)
                {
                    NCR_WARNING("GLTF - Could not load texture '{}' for '{}'.", inFilePath, name);
                    return nullptr;
                }

                mWorld.Textures.push_back(texture);
                gltfTex_to_texture[inTexture.texture] = texture;
                return texture;
            };

        auto GetAlphaMode = [](cgltf_alpha_mode inMode) -> MaterialAlphaMode
            {
                switch (inMode)
                {
                case cgltf_alpha_mode_opaque: MaterialAlphaMode::Opaque; break;
                case cgltf_alpha_mode_mask: MaterialAlphaMode::Masked; break;
                case cgltf_alpha_mode_blend: MaterialAlphaMode::Blend; break;
                }
                return MaterialAlphaMode::Opaque;
            };

        if (gltf_material.has_pbr_metallic_roughness)
        {
            material.AlbedoTexture = GetTexture(gltf_material.pbr_metallic_roughness.base_color_texture, true);
            material.RoughnessMetalnessTexture = GetTexture(gltf_material.pbr_metallic_roughness.metallic_roughness_texture, false);
            material.BaseColorFactor.x = gltf_material.pbr_metallic_roughness.base_color_factor[0];
            material.BaseColorFactor.y = gltf_material.pbr_metallic_roughness.base_color_factor[1];
            material.BaseColorFactor.z = gltf_material.pbr_metallic_roughness.base_color_factor[2];
            material.BaseColorFactor.w = gltf_material.pbr_metallic_roughness.base_color_factor[3];
            material.RoughnessFactor = gltf_material.pbr_metallic_roughness.roughness_factor;
            material.MetalnessFactor = gltf_material.pbr_metallic_roughness.metallic_factor;
        }
        else if (gltf_material.has_pbr_specular_glossiness)
        {
            int a = 5;
        }

        material.AlphaCutoff = gltf_material.alpha_mode == cgltf_alpha_mode_mask ? gltf_material.alpha_cutoff : 1.0f;
        material.AlphaMode = GetAlphaMode(gltf_material.alpha_mode);
        material.NormalTexture = GetTexture(gltf_material.normal_texture, false);
        if (gltf_material.name)
            material.Name = gltf_material.name;
    }

    size_t mesh_count = 0;
    for (size_t i = 0; i < data->meshes_count; i++)
    {
        const cgltf_mesh& mesh = data->meshes[i];
        mesh_count += mesh.primitives_count;
    }

    std::vector<MeshData> mesh_datas;
    mesh_datas.reserve(mesh_count);
    std::vector<uint32_t> mesh_indices;
    mesh_indices.reserve(mesh_count);

    for (size_t mi = 0; mi < data->meshes_count; mi++)
    {
        const cgltf_mesh& mesh = data->meshes[mi];

        for (size_t pi = 0; pi < mesh.primitives_count; pi++)
        {
            const cgltf_primitive& primitive = mesh.primitives[pi];

            uint32_t mesh_idx = (uint32_t)mWorld.Meshes.size();
            mWorld.Meshes.emplace_back();
            mesh_indices.push_back(mesh_idx);
            MeshData& mesh_data = mesh_datas.emplace_back();
            mesh_to_index[&primitive] = mesh_idx;

            mesh_data.Indices.resize(primitive.indices->count);
            for (size_t i = 0; i < primitive.indices->count; i += 3)
            {
                mesh_data.Indices[i + 0] = (uint32_t)cgltf_accessor_read_index(primitive.indices, i + 0);
                mesh_data.Indices[i + 1] = (uint32_t)cgltf_accessor_read_index(primitive.indices, i + 2);
                mesh_data.Indices[i + 2] = (uint32_t)cgltf_accessor_read_index(primitive.indices, i + 1);
            }

            for (size_t attrib_idx = 0; attrib_idx < primitive.attributes_count; attrib_idx++)
            {
                const cgltf_attribute& attribute = primitive.attributes[attrib_idx];
                if (attribute.type == cgltf_attribute_type_position)
                {
                    mesh_data.PositionsStream.resize(attribute.data->count);
                    uint32_t floats_read = cgltf_accessor_unpack_floats(attribute.data, &mesh_data.PositionsStream[0].x, attribute.data->count * 3);
                    NCR_ASSERT(floats_read > 0);
                }
                else if (attribute.type == cgltf_attribute_type_normal)
                {
                    mesh_data.NormalsStream.resize(attribute.data->count);
                    uint32_t floats_read = cgltf_accessor_unpack_floats(attribute.data, &mesh_data.NormalsStream[0].x, attribute.data->count * 3);
                    NCR_ASSERT(floats_read > 0);
                }
                else if (attribute.type == cgltf_attribute_type_texcoord)
                {
                    mesh_data.UVsStream.resize(attribute.data->count);
                    uint32_t floats_read = cgltf_accessor_unpack_floats(attribute.data, &mesh_data.UVsStream[0].x, attribute.data->count * 2);
                    NCR_ASSERT(floats_read > 0);
                }
            }
        }
    }

    for (size_t i = 0; i < mesh_datas.size(); i++)
    {
        OptimizeMeshDataAndBuildMeshlets(mesh_datas[i]);
        UploadMesh(mDevice, mesh_datas[i], mWorld.Meshes[i]);
    }

    for (size_t i = 0; i < data->nodes_count; i++)
    {
        const cgltf_node& node = data->nodes[i];
        if (node.mesh)
        {
            Matrix local_to_world;
            cgltf_node_transform_local(&node, &local_to_world.m[0][0]);

            for (size_t pi = 0; pi < node.mesh->primitives_count; pi++)
            {
                const cgltf_primitive& primitive = node.mesh->primitives[pi];

                Instance& instance = mWorld.Instances.emplace_back();
                instance.MeshIdx = mesh_to_index.at(&primitive);
                instance.MaterialIdx = material_to_index.at(primitive.material);

                // Need to invert along the z axis otherwise gltf models have front faces culled
                instance.LocalToWorld = local_to_world * Matrix::CreateScale(1.0f, 1.0f, -1.0f);
            }
        }
    }

    cgltf_free(data);
    return true;
}
