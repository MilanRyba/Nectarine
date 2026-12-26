#include "Common.hlsli"
#include "CommonGetters.hlsli"
#include "Samplers.hlsli"

struct InstanceConstants
{
    uint Idx;
};
ConstantBuffer<InstanceConstants> cInstance : register(b0);

struct PassConstants
{
    uint3 FroxelGridDim; // Dimensions of the froxel grid
    uint FroxelLightCountSRV;
    uint2 FroxelSize; // Size in pixels of a froxel in screen space
    float2 FroxelGridParams; // X = scale, Y = bias for calculating the a slice from depth. See Froxelizer.
    
    uint FroxelLightIndicesSRV;
    uint EnableNormalMaps;
    uint EnableFroxelViz;
    uint EnableClusteredForward;
};
ConstantBuffer<PassConstants> cPass : register(b1);

#include "Surface_Shading.hlsli"

struct PixelShaderInputs
{
    float4 Position : SV_POSITION;
    float3 PositionWS : POSITION_WS;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT;
    float2 UV : UV;
    nointerpolation uint MeshletIdx : MESHLET_IDX;
};

struct Vertex
{
    float3 Position;
    float3 Normal;
    float4 Tangent;
    float2 UV;
};

Vertex LoadVertexAttributes(MeshData inMesh, uint inVertexId)
{
    // TODO: Later, this is where we will do unpacking
    Vertex v;
    v.Position = inMesh.DataBuffer.LoadObject<float3>(inVertexId, inMesh.PositionsOffset);
    v.Normal = inMesh.DataBuffer.LoadObject<float3>(inVertexId, inMesh.NormalsOffset);
    v.Tangent = inMesh.DataBuffer.LoadObject<float4>(inVertexId, inMesh.TangentsOffset);
    v.UV = inMesh.DataBuffer.LoadObject<float2>(inVertexId, inMesh.UVsOffset);
    return v;
}

PixelShaderInputs GetPixelShaderInputs(MeshData inMesh, uint inVertexId, float4x4 inLocalToWorld, uint inMeshletIdx)
{
    Vertex v = LoadVertexAttributes(inMesh, inVertexId);
    
    PixelShaderInputs psi;
    float4 positionWS = mul(inLocalToWorld, float4(v.Position, 1.0));
    psi.PositionWS = positionWS.xyz;
    psi.Position = mul(cView.WorldToClip, positionWS);
    
    psi.Normal = normalize(mul((float3x3)inLocalToWorld, v.Normal));
    psi.Tangent = float4(normalize(mul((float3x3)inLocalToWorld, v.Tangent.xyz)), v.Tangent.w);
    psi.UV = v.UV;
    psi.MeshletIdx = inMeshletIdx;
    
    return psi;
}

PixelShaderInputs VSMain(uint inVertexId : SV_VertexID)
{
    InstanceData instance = GetInstance(cInstance.Idx);
    MeshData mesh = GetMesh(instance.MeshIdx);

    PixelShaderInputs psi = GetPixelShaderInputs(mesh, inVertexId, instance.LocalToWorld, 1);
    return psi;
}

#define NUM_MESH_SHADER_THREADS 32

[NumThreads(NUM_MESH_SHADER_THREADS, 1, 1)]
[OutputTopology("triangle")]
void MSMain(
    in uint groupThreadId : SV_GroupThreadID,
    in uint groupId : SV_GroupID,
    out indices uint3 triangles[cMeshletMaxTriangles],
    out vertices PixelShaderInputs vertices[cMeshletMaxVertices]
)
{
    InstanceData instance = GetInstance(cInstance.Idx);
    MeshData mesh = GetMesh(instance.MeshIdx);
    
    Meshlet meshlet = mesh.DataBuffer.LoadObject<Meshlet>(groupId, mesh.MeshletsOffset);
    SetMeshOutputCounts(meshlet.VertexCount, meshlet.TriangleCount);
        
    for (uint i = groupThreadId; i < meshlet.VertexCount; i += NUM_MESH_SHADER_THREADS)
    {
        uint vertex_id = mesh.DataBuffer.LoadObject<uint>(meshlet.VertexOffset + i, mesh.MeshletVerticesOffset);
        PixelShaderInputs psi = GetPixelShaderInputs(mesh, vertex_id, instance.LocalToWorld, groupId);
        vertices[i] = psi;
    }
    
    for (uint trig_idx = groupThreadId; trig_idx < meshlet.TriangleCount; trig_idx += NUM_MESH_SHADER_THREADS)
    {
        Meshlet::Triangle trig = mesh.DataBuffer.LoadObject<Meshlet::Triangle>(meshlet.TriangleOffset + trig_idx, mesh.MeshletTrianglesOffset);
        triangles[trig_idx] = uint3(trig.V0, trig.V1, trig.V2);
    }
}

// This function could serve as some sort of shader graph in Unity or Unreal.
// Based on the mateial that you get, output whatever (color, roughness, ...) you want into the output struct.
// Though we would have to expose stuff like ShadingParams globally.
void GetMaterialInputs(const MaterialData inMaterialData, float2 inUV, out MaterialInputs outMaterial)
{
    outMaterial.BaseColor = inMaterialData.BaseColorFactor;
    if (inMaterialData.AlbedoTexture.IsValid())
        outMaterial.BaseColor.rgb *= inMaterialData.AlbedoTexture.Get().Sample(SamplerAnisotropicWrap, inUV).rgb;
    
    if (inMaterialData.NormalTexture.IsValid())
    {
        float3 normalTS = inMaterialData.NormalTexture.Get().Sample(SamplerAnisotropicWrap, inUV).rgb;
        normalTS = normalTS * 2.0 - 1.0; // [0, 1] -> [-1, 1]
        outMaterial.Normal = normalize(normalTS);
    }
    
    outMaterial.Roughness = inMaterialData.RoughnessFactor;
    outMaterial.Metalness = inMaterialData.MetalnessFactor;
    if (inMaterialData.RoughnessMetalnessTexture.IsValid())
    {
        float4 rm_sample = inMaterialData.RoughnessMetalnessTexture.Get().Sample(SamplerAnisotropicWrap, inUV);
        outMaterial.Roughness *= rm_sample.g;
        outMaterial.Metalness *= rm_sample.b;
    }
    
    outMaterial.Reflectance = 0.5;
}

// Convert device depth to a linear view space depth.
float LinearizeDepth(float inDeviceDepth, float inNearPlane, float inFarPlane)
{
    return (inNearPlane * inFarPlane) / (inFarPlane - inDeviceDepth * (inFarPlane - inNearPlane));
}

uint GetFroxelIndex(const float2 inScreenPos, float inViewDepth)
{
    uint3 froxel_coord;
    froxel_coord.xy = uint2(floor(inScreenPos / cPass.FroxelSize));
    froxel_coord.z = (uint)floor(log(max(inViewDepth, cView.NearPlane)) * cPass.FroxelGridParams.x - cPass.FroxelGridParams.y);

    froxel_coord = min(froxel_coord, cPass.FroxelGridDim - 1);
    return Flatten3D(froxel_coord, cPass.FroxelGridDim.xy);
}

float4 PSMain(PixelShaderInputs inPSI) : SV_Target
{
    InstanceData instance = GetInstance(cInstance.Idx);
    MaterialData material = GetMaterial(instance.MaterialIdx);
    
    // Setup shading params 
    Shading.WorldPosition = inPSI.PositionWS;
    Shading.View = normalize(cView.CameraPosition - inPSI.PositionWS);
    Shading.GeometricNormal = normalize(inPSI.Normal);
    
    MaterialInputs material_inputs;
    GetMaterialInputs(material, inPSI.UV, material_inputs);

    // Compute the remaining shading params that depend on the material    
    float3 T = inPSI.Tangent.xyz * inPSI.Tangent.w;
    float3 B = cross(Shading.GeometricNormal, T);
    float3x3 TBN = float3x3(T, B, Shading.GeometricNormal);
    Shading.Normal = normalize(mul(material_inputs.Normal, TBN));
    // if (cPass.EnableNormalMaps)
    // else
    //     Shading.Normal = Shading.GeometricNormal;
        
    Shading.NoV = ClampNoV(dot(Shading.Normal, Shading.View));
    Shading.Reflected = reflect(-Shading.View, Shading.Normal);
    
    Shading.FroxelIdx = GetFroxelIndex(inPSI.Position.xy, LinearizeDepth(inPSI.Position.z, cView.NearPlane, cView.FarPlane));
    
    float4 color = EvaluateMaterial(material_inputs);
    return color;
}
