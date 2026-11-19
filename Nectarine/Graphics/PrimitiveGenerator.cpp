#include "Pch.h"
#include "PrimitiveGenerator.h"

PrimitiveMeshData PrimitiveMeshGenerator::CreateCube(float inWidth, float inHeight, float inDepth, uint32_t inNumSubdivisions)
{
    PrimitiveMeshData mesh_data;

    PrimitiveMeshVertex v[24];

    float w2 = inWidth * 0.5f;
    float h2 = inHeight * 0.5f;
    float d2 = inDepth * 0.5f;

    // Front face
    v[0] = PrimitiveMeshVertex(Vector3(-w2, -h2, -d2), Vector2(0.0f, 1.0f), -Vector3::UnitZ, Vector3::UnitX);
    v[1] = PrimitiveMeshVertex(Vector3(-w2, +h2, -d2), Vector2(0.0f, 0.0f), -Vector3::UnitZ, Vector3::UnitX);
    v[2] = PrimitiveMeshVertex(Vector3(+w2, +h2, -d2), Vector2(1.0f, 0.0f), -Vector3::UnitZ, Vector3::UnitX);
    v[3] = PrimitiveMeshVertex(Vector3(+w2, -h2, -d2), Vector2(1.0f, 1.0f), -Vector3::UnitZ, Vector3::UnitX);

    // Back face
    v[4] = PrimitiveMeshVertex(Vector3(-w2, -h2, +d2), Vector2(1.0f, 1.0f), Vector3::UnitZ, -Vector3::UnitX);
    v[5] = PrimitiveMeshVertex(Vector3(+w2, -h2, +d2), Vector2(0.0f, 1.0f), Vector3::UnitZ, -Vector3::UnitX);
    v[6] = PrimitiveMeshVertex(Vector3(+w2, +h2, +d2), Vector2(0.0f, 0.0f), Vector3::UnitZ, -Vector3::UnitX);
    v[7] = PrimitiveMeshVertex(Vector3(-w2, +h2, +d2), Vector2(1.0f, 0.0f), Vector3::UnitZ, -Vector3::UnitX);

    // Top face
    v[8]  = PrimitiveMeshVertex(Vector3(-w2, +h2, -d2), Vector2(0.0f, 1.0f), Vector3::UnitY, Vector3::UnitX);
    v[9]  = PrimitiveMeshVertex(Vector3(-w2, +h2, +d2), Vector2(0.0f, 0.0f), Vector3::UnitY, Vector3::UnitX);
    v[10] = PrimitiveMeshVertex(Vector3(+w2, +h2, +d2), Vector2(1.0f, 0.0f), Vector3::UnitY, Vector3::UnitX);
    v[11] = PrimitiveMeshVertex(Vector3(+w2, +h2, -d2), Vector2(1.0f, 1.0f), Vector3::UnitY, Vector3::UnitX);

    // Bottom face
    v[12] = PrimitiveMeshVertex(Vector3(-w2, -h2, -d2), Vector2(1.0f, 1.0f), -Vector3::UnitY, -Vector3::UnitX);
    v[13] = PrimitiveMeshVertex(Vector3(+w2, -h2, -d2), Vector2(0.0f, 1.0f), -Vector3::UnitY, -Vector3::UnitX);
    v[14] = PrimitiveMeshVertex(Vector3(+w2, -h2, +d2), Vector2(0.0f, 0.0f), -Vector3::UnitY, -Vector3::UnitX);
    v[15] = PrimitiveMeshVertex(Vector3(-w2, -h2, +d2), Vector2(1.0f, 0.0f), -Vector3::UnitY, -Vector3::UnitX);

    // Left face
    v[16] = PrimitiveMeshVertex(Vector3(-w2, -h2, +d2), Vector2(0.0f, 1.0f), -Vector3::UnitX, -Vector3::UnitZ);
    v[17] = PrimitiveMeshVertex(Vector3(-w2, +h2, +d2), Vector2(0.0f, 0.0f), -Vector3::UnitX, -Vector3::UnitZ);
    v[18] = PrimitiveMeshVertex(Vector3(-w2, +h2, -d2), Vector2(1.0f, 0.0f), -Vector3::UnitX, -Vector3::UnitZ);
    v[19] = PrimitiveMeshVertex(Vector3(-w2, -h2, -d2), Vector2(1.0f, 1.0f), -Vector3::UnitX, -Vector3::UnitZ);

    // Right face
    v[20] = PrimitiveMeshVertex(Vector3(+w2, -h2, -d2), Vector2(0.0f, 1.0f), Vector3::UnitX, Vector3::UnitZ);
    v[21] = PrimitiveMeshVertex(Vector3(+w2, +h2, -d2), Vector2(0.0f, 0.0f), Vector3::UnitX, Vector3::UnitZ);
    v[22] = PrimitiveMeshVertex(Vector3(+w2, +h2, +d2), Vector2(1.0f, 0.0f), Vector3::UnitX, Vector3::UnitZ);
    v[23] = PrimitiveMeshVertex(Vector3(+w2, -h2, +d2), Vector2(1.0f, 1.0f), Vector3::UnitX, Vector3::UnitZ);

    mesh_data.Vertices.assign(&v[0], &v[24]);

    uint32_t i[36];

    // Front face
    i[0] = 0; i[1] = 1; i[2] = 2;
    i[3] = 0; i[4] = 2; i[5] = 3;

    // Back face
    i[6] = 4; i[7]  = 5; i[8]  = 6;
    i[9] = 4; i[10] = 6; i[11] = 7;

    // Top face
    i[12] = 8; i[13] =  9; i[14] = 10;
    i[15] = 8; i[16] = 10; i[17] = 11;

    // Bottom face
    i[18] = 12; i[19] = 13; i[20] = 14;
    i[21] = 12; i[22] = 14; i[23] = 15;

    // Left face
    i[24] = 16; i[25] = 17; i[26] = 18;
    i[27] = 16; i[28] = 18; i[29] = 19;

    // Right face
    i[30] = 20; i[31] = 21; i[32] = 22;
    i[33] = 20; i[34] = 22; i[35] = 23;

    mesh_data.Indices.assign(&i[0], &i[36]);

    // TODO: Subdivive

    return mesh_data;
}

PrimitiveMeshData PrimitiveMeshGenerator::CreateCylinder(
    float inBottomRadius, float inTopRadius, float inHeight, uint32_t inNumSubdivisionsAxis, uint32_t inNumSubdivisionsHeight)
{
    PrimitiveMeshData mesh_data;

    float subdivision_height = inHeight / inNumSubdivisionsHeight;

    // The amount to increase radius as we build up each subdivision from bottom to top
    float radius_delta = (inTopRadius - inBottomRadius) / inNumSubdivisionsHeight;

    uint32_t ring_count = inNumSubdivisionsHeight + 1;

    for (uint32_t ring_idx = 0; ring_idx < ring_count; ring_idx++)
    {
        float ring_height = -0.5f * inHeight + ring_idx * subdivision_height;
        float ring_radius = inBottomRadius + ring_idx * radius_delta;

        float vertex_angle_delta = 2.0f * Math::Pi / inNumSubdivisionsAxis;
        for (uint32_t vertex_idx = 0; vertex_idx <= inNumSubdivisionsAxis; vertex_idx++)
        {
            PrimitiveMeshVertex v;

            float c = cosf(vertex_idx * vertex_angle_delta);
            float s = sinf(vertex_idx * vertex_angle_delta);
            v.Position = Vector3(c * ring_radius, ring_height, s * ring_radius);

            v.UV.x = (float)vertex_idx / inNumSubdivisionsAxis;
            v.UV.y = 1.0f - (float)ring_idx / inNumSubdivisionsHeight;

            v.Tangent = Vector3(-s, 0.0f, c);

            float radius_difference = inBottomRadius - inTopRadius;
            Vector3 bitangent(radius_difference * c, -inHeight, radius_difference * s);
            v.Normal = v.Tangent.Cross(bitangent);
            v.Normal.Normalize();

            mesh_data.Vertices.push_back(v);
        }
    }

    uint32_t num_ring_vertices = inNumSubdivisionsAxis + 1;

    for (uint32_t stack_idx = 0; stack_idx < inNumSubdivisionsHeight; stack_idx++)
    {
        for (uint32_t slice_idx = 0; slice_idx < inNumSubdivisionsAxis; slice_idx++)
        {
            // j-th  (j + 1)-th
            // slice  slice
            // X----X----X
            // |   /|   /|
            // |  / |  / |
            // | /  | /  |
            // |/   |/   |            
            // B----C----X (i + 1)-th ring
            // |   /|   /|
            // |  / |  / |
            // | /  | /  |
            // |/   |/   |
            // A----D----X i-th ring

            uint32_t A =  stack_idx      * num_ring_vertices +  slice_idx;
            uint32_t B = (stack_idx + 1) * num_ring_vertices +  slice_idx;      // Move to the upper ring (stack)
            uint32_t C = (stack_idx + 1) * num_ring_vertices + (slice_idx + 1); // Move to the upper ring and the next slice
            uint32_t D =  stack_idx      * num_ring_vertices + (slice_idx + 1); // Move to the next slice

            mesh_data.Indices.push_back(A);
            mesh_data.Indices.push_back(B);
            mesh_data.Indices.push_back(C);

            mesh_data.Indices.push_back(A);
            mesh_data.Indices.push_back(C);
            mesh_data.Indices.push_back(D);
        }
    }

    BuildCylinderCap(true, inTopRadius, inHeight, inNumSubdivisionsAxis, inNumSubdivisionsHeight, mesh_data);
    BuildCylinderCap(false, inBottomRadius, inHeight, inNumSubdivisionsAxis, inNumSubdivisionsHeight, mesh_data);

    return mesh_data;
}

PrimitiveMeshData PrimitiveMeshGenerator::CreatePlane(float inWidth, float inDepth, uint32_t inSubdivisionsWidth, uint32_t inSubdivisionsDepth)
{
    PrimitiveMeshData mesh_data;

    uint32_t vertex_count = inSubdivisionsWidth * inSubdivisionsDepth;
    uint32_t face_count = (inSubdivisionsWidth - 1) * (inSubdivisionsDepth - 1) * 2;

    float half_width = inWidth * 0.5f;
    float half_depth = inDepth * 0.5f;

    float dx = inWidth / (inSubdivisionsWidth - 1);
    float dz = inDepth / (inSubdivisionsDepth - 1);

    float du = 1.0f / (inSubdivisionsWidth - 1);
    float dv = 1.0f / (inSubdivisionsDepth - 1);

    mesh_data.Vertices.resize(vertex_count);
    for (uint32_t i = 0; i < inSubdivisionsDepth; i++)
    {
        float z = half_depth - i * dz;
        for (uint32_t j = 0; j < inSubdivisionsWidth; j++)
        {
            float x = -half_width + j * dx;

            mesh_data.Vertices[i * inSubdivisionsWidth + j].Position = Vector3(x, 0.0f, z);
            mesh_data.Vertices[i * inSubdivisionsWidth + j].UV = Vector2(j * du, i * dv);
            mesh_data.Vertices[i * inSubdivisionsWidth + j].Normal = Vector3::UnitY;
            mesh_data.Vertices[i * inSubdivisionsWidth + j].Tangent = Vector3::UnitX;
        }
    }

    mesh_data.Indices.resize(face_count * 3);

    uint32_t k = 0;
    for (uint32_t i = 0; i < inSubdivisionsDepth - 1; i++)
    {
        for (uint32_t j = 0; j < inSubdivisionsWidth - 1; j++)
        {
            mesh_data.Indices[k + 0] = i * inSubdivisionsWidth + j;
            mesh_data.Indices[k + 1] = i * inSubdivisionsWidth + j + 1;
            mesh_data.Indices[k + 2] = (i + 1) * inSubdivisionsWidth + j;

            mesh_data.Indices[k + 3] = (i + 1) * inSubdivisionsWidth + j;
            mesh_data.Indices[k + 4] = i * inSubdivisionsWidth + j + 1;
            mesh_data.Indices[k + 5] = (i + 1) * inSubdivisionsWidth + j + 1;

            k += 6;
        }
    }

    return mesh_data;
}

void PrimitiveMeshGenerator::BuildCylinderCap(bool inTopCap, float inRadius, float inHeight, 
    uint32_t inNumSubdivisionsAxis, uint32_t inNumSubdivisionsHeight, PrimitiveMeshData& outMeshData)
{
    uint32_t base_idx = (uint32_t)outMeshData.Vertices.size();

    float y = 0.5f * inHeight * (inTopCap ? 1.0f : -1.0f);
    float vertex_angle_delta = 2.0f * Math::Pi / inNumSubdivisionsAxis;

    // Duplicate cap ring vertices
    for (uint32_t vertex_idx = 0; vertex_idx <= inNumSubdivisionsAxis; vertex_idx++)
    {
        float x = inRadius * cosf(vertex_idx * vertex_angle_delta);
        float z = inRadius * sinf(vertex_idx * vertex_angle_delta);

        float u = x / inHeight + 0.5f;
        float v = z / inHeight + 0.5f;

        PrimitiveMeshVertex vertex;
        vertex.Position = Vector3(x, y, z);
        vertex.UV = Vector2(u, v);
        vertex.Normal = inTopCap ? Vector3::UnitY : -Vector3::UnitY;
        vertex.Tangent = Vector3::UnitX;
        outMeshData.Vertices.push_back(vertex);
    }

    // Add cap center vertex
    PrimitiveMeshVertex v;
    v.Position = Vector3(0.0f, y, 0.0f);
    v.UV = Vector2(0.5f, 0.5f);
    v.Normal = inTopCap ? Vector3::UnitY : -Vector3::UnitY;
    v.Tangent = Vector3::UnitX;
    outMeshData.Vertices.push_back(v);

    // Index of the center vertex
    uint32_t center_idx = (uint32_t)outMeshData.Vertices.size() - 1;

    for (uint32_t i = 0; i < inNumSubdivisionsAxis; i++)
    {
        outMeshData.Indices.push_back(center_idx);

        if (inTopCap)
        {
            outMeshData.Indices.push_back(base_idx + i + 1);
            outMeshData.Indices.push_back(base_idx + i);
        }
        else
        {
            outMeshData.Indices.push_back(base_idx + i + 1);
            outMeshData.Indices.push_back(base_idx + i);
        }
    }
}

SubmeshGeometry PrimitiveMeshData::AppendSubmesh(const PrimitiveMeshData& inMeshData)
{
    // Create the submesh structure
    SubmeshGeometry submesh;
    submesh.IndexCount = static_cast<uint32_t>(inMeshData.Indices.size());
    submesh.StartIndexLocation = static_cast<uint32_t>(Indices.size());
    submesh.BaseVertexLocation = static_cast<uint32_t>(Vertices.size());

    // Append vertex and index data
    Vertices.insert(Vertices.end(), inMeshData.Vertices.begin(), inMeshData.Vertices.end());
    Indices.insert(Indices.end(), inMeshData.Indices.begin(), inMeshData.Indices.end());

    return submesh;
}
