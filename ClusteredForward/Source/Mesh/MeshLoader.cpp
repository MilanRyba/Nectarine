#include "Nectarine/Pch.h"

#include "MeshLoader.h"
#include "Mesh.h"

#include "Source/World.h"

#include "Nectarine/Core/FileSystem.h"
#include "Nectarine/Core/SystemTime.h"
#include "Nectarine/RHI/Device.h"
#include "Nectarine/RHI/Buffer.h"

#include "Assets/Shaders/SharedWithShaders.h"

#include "meshoptimizer.h"
#include "cgltf.h"

MeshLoader::MeshLoader(Device* inDevice, World& inWorld)
	: mDevice(inDevice), mWorld(inWorld) {}

struct MeshData
{
    std::vector<Vector3> PositionsStream;
    std::vector<Vector3> NormalsStream;
    std::vector<Vector4> TangentsStream;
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
    meshopt_remapVertexBuffer(inMeshData.PositionsStream.data(), inMeshData.PositionsStream.data(), inMeshData.PositionsStream.size(), sizeof(Vector3), remap.data());
    meshopt_remapVertexBuffer(inMeshData.NormalsStream.data(), inMeshData.NormalsStream.data(), inMeshData.NormalsStream.size(), sizeof(Vector3), remap.data());
    meshopt_remapVertexBuffer(inMeshData.TangentsStream.data(), inMeshData.TangentsStream.data(), inMeshData.TangentsStream.size(), sizeof(Vector4), remap.data());
    meshopt_remapVertexBuffer(inMeshData.UVsStream.data(), inMeshData.UVsStream.data(), inMeshData.UVsStream.size(), sizeof(Vector2), remap.data());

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
    using VertexTangentStream = Vector4;
    using VertexUVStream = Vector2;

    buffer_size += Math::AlignUp<uint64_t>(inMeshData.Indices.size() * sizeof(uint32_t), BufferAlignment);
    buffer_size += Math::AlignUp<uint64_t>(inMeshData.PositionsStream.size() * sizeof(VertexPositionStream), BufferAlignment);
    buffer_size += Math::AlignUp<uint64_t>(inMeshData.NormalsStream.size() * sizeof(VertexNormalStream), BufferAlignment);
    buffer_size += Math::AlignUp<uint64_t>(inMeshData.PositionsStream.size() * sizeof(VertexTangentStream), BufferAlignment);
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

    DirectX::BoundingBox bounds;
    bounds.CreateFromPoints(bounds, inMeshData.PositionsStream.size(), (DirectX::XMFLOAT3*)inMeshData.PositionsStream.data(), sizeof(Vector3));

    outMesh.AABox = bounds;

    {
        outMesh.PositionsStream = VertexBufferView(geometry_buffer->GetGPUAddress() + data_offset,
            (uint32_t)inMeshData.PositionsStream.size(), sizeof(VertexPositionStream), (uint32_t)data_offset);
        VertexPositionStream* stream = (VertexPositionStream*)(mapped_memory + data_offset);
        for (const Vector3& position : inMeshData.PositionsStream)
            *stream++ = position;

        data_offset = Math::AlignUp(data_offset + inMeshData.PositionsStream.size() * sizeof(VertexPositionStream), BufferAlignment);
    }

    {
        outMesh.NormalsStream = VertexBufferView(geometry_buffer->GetGPUAddress() + data_offset,
            (uint32_t)inMeshData.NormalsStream.size(), sizeof(VertexNormalStream), (uint32_t)data_offset);
        VertexNormalStream* stream = (VertexNormalStream*)(mapped_memory + data_offset);
        for (const Vector3& normal : inMeshData.NormalsStream)
            *stream++ = normal;

        data_offset = Math::AlignUp(data_offset + inMeshData.NormalsStream.size() * sizeof(VertexNormalStream), BufferAlignment);
    }

    {
        outMesh.TangentsStream = VertexBufferView(geometry_buffer->GetGPUAddress() + data_offset,
            (uint32_t)inMeshData.PositionsStream.size(), sizeof(VertexTangentStream), (uint32_t)data_offset);
        VertexTangentStream* stream = (VertexTangentStream*)(mapped_memory + data_offset);
        for (size_t i = 0; i < inMeshData.PositionsStream.size(); i++)
        {
            *stream++ = inMeshData.TangentsStream.empty() ? Vector4(1, 0, 0, 1) : inMeshData.TangentsStream[i];
        }

        data_offset = Math::AlignUp(data_offset + inMeshData.PositionsStream.size() * sizeof(VertexTangentStream), BufferAlignment);
    }

    {
        outMesh.UVsStream = VertexBufferView(geometry_buffer->GetGPUAddress() + data_offset,
            (uint32_t)inMeshData.UVsStream.size(), sizeof(VertexUVStream), (uint32_t)data_offset);
        VertexUVStream* stream = (VertexUVStream*)(mapped_memory + data_offset);
        for (const Vector2& uv : inMeshData.UVsStream)
            *stream++ = uv;

        data_offset = Math::AlignUp(data_offset + inMeshData.UVsStream.size() * sizeof(VertexUVStream), BufferAlignment);
    }

    {
        outMesh.Indices = IndexBufferView(geometry_buffer->GetGPUAddress() + data_offset,
            (uint32_t)inMeshData.Indices.size(), DXGI_FORMAT_R32_UINT, (uint32_t)data_offset);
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

void MeshLoader::Load(const char* inFilePath)
{
    NCR_ASSERT_MSG(Path::GetExtension(inFilePath) == "gltf", "ClusteredForward Application only loads gltf asset files (not even glb).");
    LoadGltf(inFilePath);
}

void MeshLoader::LoadGltf(const char* inFilePath)
{
    CpuTimer timer;
    timer.Start();

    cgltf_options options = {};
    cgltf_data* data = nullptr;
    // TODO: It would be nice to have formatted messages
    NCR_VERIFY_MSG(cgltf_parse_file(&options, inFilePath, &data) == cgltf_result_success, "Failed to load gltf asset.");

    // TODO: It would be nice to have formatted messages
    NCR_VERIFY_MSG(cgltf_load_buffers(&options, data, inFilePath) == cgltf_result_success, "Failed to load buffers from a gltf asset.");

    std::unordered_map<const cgltf_texture*, Texture*> gltfTex_to_texture;
    std::unordered_map<const cgltf_material*, uint32_t> material_to_index;
    material_to_index[nullptr] = 0; // When missing material use a default one
    std::unordered_map<const cgltf_primitive*, uint32_t> mesh_to_index;

    for (size_t i = 0; i < data->materials_count; i++)
    {
        const cgltf_material& gltf_material = data->materials[i];

        material_to_index[&gltf_material] = (uint32_t)mWorld.Materials.size();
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
                case cgltf_alpha_mode_opaque: return MaterialAlphaMode::Opaque;
                case cgltf_alpha_mode_mask: return MaterialAlphaMode::Masked;
                case cgltf_alpha_mode_blend: return MaterialAlphaMode::Blend;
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
            // TODO: Handle specular glossiness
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
                    NCR_VERIFY(cgltf_accessor_unpack_floats(attribute.data, &mesh_data.PositionsStream[0].x, attribute.data->count * 3) > 0);
                }
                else if (attribute.type == cgltf_attribute_type_normal)
                {
                    mesh_data.NormalsStream.resize(attribute.data->count);
                    NCR_VERIFY(cgltf_accessor_unpack_floats(attribute.data, &mesh_data.NormalsStream[0].x, attribute.data->count * 3) > 0);
                }
                else if (attribute.type == cgltf_attribute_type_tangent)
                {
                    mesh_data.TangentsStream.resize(attribute.data->count);
                    NCR_VERIFY(cgltf_accessor_unpack_floats(attribute.data, &mesh_data.TangentsStream[0].x, attribute.data->count * 4) > 0);
                }
                else if (attribute.type == cgltf_attribute_type_texcoord)
                {
                    mesh_data.UVsStream.resize(attribute.data->count);
                    NCR_VERIFY(cgltf_accessor_unpack_floats(attribute.data, &mesh_data.UVsStream[0].x, attribute.data->count * 2) > 0);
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

                Mesh& mesh = mWorld.Meshes[instance.MeshIdx];
                mesh.AABox.Transform(mesh.AABox, instance.LocalToWorld);
            }
        }
    }

    cgltf_free(data);

    timer.Stop();
    NCR_INFO("Loading '{}' took {:.2}s.", inFilePath, timer.GetTime());
}
