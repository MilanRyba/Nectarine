#include "Bindless.hlsli"
#include "SharedWithShaders.h"
#include "Nectarine/Shaders/Random.hlsli"
#include "Nectarine/Shaders/GT7.hlsli"
#include "Nectarine/Shaders/Samplers.hlsli"
#include "Nectarine/Shaders/Common.hlsli"

struct PixelShaderInputs
{
    float4 PositionH : SV_POSITION;
    float3 PositionWS : POSITION_WS;
    float3 Normal : NORMAL;
    float4 Tangent : TANGENT;
    float2 UV : UV;
    nointerpolation uint MeshletIdx : MESHLET_IDX;
};

struct InstanceConstants
{
    uint Idx;
};

struct PassConstants
{
    float3 AmbientLight;
    uint NumLights;
    uint EnableNormalMaps;
    uint FlipNormalSample;
};

#define LIGHT_TYPE_DIRECTIONAL 0
#define LIGHT_TYPE_POINT 1
#define LIGHT_TYPE_SPOT 2

ConstantBuffer<InstanceConstants> gInstanceConstants : register(b0);
ConstantBuffer<PassConstants> gPassConstants : register(b1);
StructuredBuffer<ViewConstants> gViewBuffer : register(t2);
static const ViewConstants gViewConstants = gViewBuffer[0];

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
    psi.PositionH = mul(gViewConstants.WorldToClip, positionWS);
    
    psi.Normal = normalize(mul((float3x3)inLocalToWorld, v.Normal));
    psi.Tangent = float4(normalize(mul((float3x3)inLocalToWorld, v.Tangent.xyz)), v.Tangent.w);
    psi.UV = v.UV;
    psi.MeshletIdx = inMeshletIdx;
    
    return psi;
}

PixelShaderInputs VSMain(uint inVertexId : SV_VertexID)
{
    InstanceData instance = gViewConstants.InstancesBuffer[gInstanceConstants.Idx];
    MeshData mesh = gViewConstants.MeshesBuffer[instance.MeshIdx];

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
    InstanceData instance = gViewConstants.InstancesBuffer.Get()[gInstanceConstants.Idx];
    MeshData mesh = gViewConstants.MeshesBuffer[instance.MeshIdx];
    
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

float3 HashColor(uint id)
{
    uint h = id * 1664525u + 1013904223u;

    float r = ((h >> 0) & 255) / 255.0;
    float g = ((h >> 8) & 255) / 255.0;
    float b = ((h >> 16) & 255) / 255.0;

    return float3(r, g, b);
}

//=======================

float3 HSVToRGB(float3 hsv)
{
    float3 p = abs(frac(hsv.xxx + float3(0, 2.0 / 3.0, 1.0 / 3.0)) * 6 - 3);
    return hsv.z * lerp(1, saturate(p - 1), hsv.y);
}

float3 MeshletColor(uint id)
{
    float hue = frac(id * 0.61803398875);
    return HSVToRGB(float3(hue, 0.9, 0.69));
}

// https://blog.selfshadow.com/publications/s2013-shading-course/karis/s2013_pbs_epic_notes_v2.pdf
float RadialAttenuation(float3 inL, float inRadius)
{
    float dist_sq = dot(inL, inL);
    
    float numerator = Square(saturate(1.0 - Square(dist_sq * Square(rcp(inRadius)))));
    float denominator = 1.0 / (dist_sq + 1.0);
    return numerator * denominator;
}

float GetAttenuation(Light inLight, float3 inWorldPosition, out float3 outLightDirection)
{
    float attenuation = 1.0;
    outLightDirection = inLight.Direction;
    if (inLight.Type == LIGHT_TYPE_POINT || inLight.Type == LIGHT_TYPE_SPOT)
    {
        outLightDirection = inWorldPosition - inLight.Position;
        attenuation *= RadialAttenuation(outLightDirection, inLight.Range);
        
        if (inLight.Type == LIGHT_TYPE_SPOT)
        {
            // attenuation *= DirectionalAttenuation();
        }
        
        outLightDirection = normalize(outLightDirection);
    }
    
    return attenuation;
}

static const float INV_PI = 0.31830988618379067154;

struct ShadingInputs
{
    float3 BaseColor;
    float3 Normal;
    float Roughness;
    float Metalness;
    
    float3 WorldPosition;
    float3 ViewVector;
};

float3 PhongLighting(Light inLight, ShadingInputs inInputs)
{
    float3 L;
    float attenution = GetAttenuation(inLight, inInputs.WorldPosition, L);
    
    if (attenution <= 0.0)
        return 0.0;
        
    float NdotL = saturate(dot(inInputs.Normal, L));
    float diffuse = NdotL * INV_PI;
    diffuse += gPassConstants.AmbientLight.x;
    
    float specular = diffuse > 0.0 ? pow(saturate(dot(reflect(-L, inInputs.Normal), inInputs.ViewVector)), 100.0) : 0.0;
    
    return (inInputs.BaseColor * diffuse + specular) * attenution * inLight.Color * inLight.Intensity;
}

float3 CalculateLighting(ShadingInputs inInputs)
{
    float3 result = 0.0;
    for (uint i = 0; i < gPassConstants.NumLights; i++)
    {
        Light light = gViewConstants.LightsBuffer[i];
        result += PhongLighting(light, inInputs);
    }
    return result;
}

// Unpacks a 2 channel BC5 normal to xyz
float3 UnpackBC5Normal(float2 packedNormal)
{
    return float3(packedNormal, sqrt(1 - saturate(dot(packedNormal.xy, packedNormal.xy))));
}

float3 NormalSampleToWS(float3 inNormalMapSample, float3 inNormalWS, float4 inTangentWS)
{
    float3 T = inTangentWS.xyz;
    float3 B = cross(inNormalWS, T);
    float3x3 TBN = float3x3(T, B, inNormalWS);
    
    float3 normal = UnpackBC5Normal(inNormalMapSample.xy);
    normal.xy = normal.xy * 2.0 - 1.0;
    normal = normalize(normal);
    return normalize(mul(normal, TBN));
}

void PrepareShadingInputs(MaterialData inMaterial, PixelShaderInputs inPSI, out ShadingInputs outShadingInputs)
{
    float4 color = inMaterial.BaseColorFactor;
    if (inMaterial.AlbedoTexture.IsValid())
    {
        color *= inMaterial.AlbedoTexture.Get().Sample(SamplerAnisotropicWrap, inPSI.UV);
    }
    outShadingInputs.BaseColor = color.rgb;
    
    outShadingInputs.Normal = normalize(inPSI.Normal);
    if (inMaterial.NormalTexture.IsValid())
    {
        float3 normalTS = inMaterial.NormalTexture.Get().Sample(SamplerAnisotropicWrap, inPSI.UV).rgb;
        normalTS.y = 1.0 - normalTS.y;
        outShadingInputs.Normal = NormalSampleToWS(normalTS, inPSI.Normal, inPSI.Tangent);
    }
    
    outShadingInputs.Roughness = inMaterial.RoughnessFactor;
    outShadingInputs.Metalness = inMaterial.MetalnessFactor;
    if (inMaterial.RoughnessMetalnessTexture.IsValid())
    {
        float4 rm_sample = inMaterial.RoughnessMetalnessTexture.Get().Sample(SamplerAnisotropicWrap, inPSI.UV);
        outShadingInputs.Roughness *= rm_sample.g;
        outShadingInputs.Metalness *= rm_sample.b;
    }
}

float4 PSMain(PixelShaderInputs inPSI) : SV_Target
{
    InstanceData instance = gViewConstants.InstancesBuffer[gInstanceConstants.Idx];
    MaterialData material = gViewConstants.MaterialsBuffer[instance.MaterialIdx];
    
    inPSI.Tangent.xyz = inPSI.Tangent.xyz * inPSI.Tangent.w;
    
    ShadingInputs shading_inputs;
    PrepareShadingInputs(material, inPSI, shading_inputs);
    shading_inputs.WorldPosition = inPSI.PositionWS;
    shading_inputs.ViewVector = normalize(gViewConstants.CameraPosition - inPSI.PositionWS);
    
    float3 final_color = CalculateLighting(shading_inputs);
    return float4(final_color, 1.0);
}
