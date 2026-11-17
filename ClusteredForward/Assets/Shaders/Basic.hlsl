#include "Bindless.hlsli"
#include "SharedWithShaders.h"
#include "Nectarine/Shaders/Random.hlsli"
#include "Nectarine/Shaders/GT7.hlsli"
#include "Nectarine/Shaders/Samplers.hlsli"
#include "Nectarine/Shaders/Common.hlsli"

struct VertexOut
{
    float4 PositionH : SV_POSITION;
    float3 PositionWS : POSITION_WS;
    float2 UV : UV;
    float3 Normal : NORMAL;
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
    float2 UV;
};

Vertex LoadVertexAttributes(MeshData inMesh, uint inVertexId)
{
    // TODO: Later, this is where we will do unpacking
    Vertex v;
    v.Position = inMesh.DataBuffer.LoadObject<float3>(inVertexId, inMesh.PositionsOffset);
    v.Normal = inMesh.DataBuffer.LoadObject<float3>(inVertexId, inMesh.NormalsOffset);
    v.UV = inMesh.DataBuffer.LoadObject<float2>(inVertexId, inMesh.UVsOffset);
    return v;
}

VertexOut GetVertexOutput(MeshData inMesh, uint inVertexId, float4x4 inLocalToWorld, uint inMeshletIdx)
{
    Vertex v = LoadVertexAttributes(inMesh, inVertexId);
    
    VertexOut vout;
    float4 positionWS = mul(inLocalToWorld, float4(v.Position, 1.0));
    vout.PositionWS = positionWS.xyz;
    vout.PositionH = mul(gViewConstants.WorldToClip, positionWS);
    
    vout.Normal = v.Normal;
    vout.UV = v.UV;
    vout.MeshletIdx = inMeshletIdx;
    
    return vout;
}

VertexOut VSMain(uint vertexId : SV_VertexID)
{
    InstanceData instance = gViewConstants.InstancesBuffer[gInstanceConstants.Idx];
    MeshData mesh = gViewConstants.MeshesBuffer[instance.MeshIdx];

    VertexOut vout = GetVertexOutput(mesh, vertexId, instance.LocalToWorld, 1);
    return vout;
}

#define NUM_MESH_SHADER_THREADS 32

[NumThreads(NUM_MESH_SHADER_THREADS, 1, 1)]
[OutputTopology("triangle")]
void MSMain(
    in uint groupThreadId : SV_GroupThreadID,
    in uint groupId : SV_GroupID,
    out indices uint3 triangles[cMeshletMaxTriangles],
    out vertices VertexOut vertices[cMeshletMaxVertices]
)
{
    InstanceData instance = gViewConstants.InstancesBuffer[gInstanceConstants.Idx];
    MeshData mesh = gViewConstants.MeshesBuffer[instance.MeshIdx];
    
    Meshlet meshlet = mesh.DataBuffer.LoadObject<Meshlet>(groupId, mesh.MeshletsOffset);
    SetMeshOutputCounts(meshlet.VertexCount, meshlet.TriangleCount);
    
    for (uint i = groupThreadId; i < meshlet.VertexCount; i += NUM_MESH_SHADER_THREADS)
    {
        uint vertex_id = mesh.DataBuffer.LoadObject<uint>(meshlet.VertexOffset + i, mesh.MeshletVerticesOffset);
        VertexOut vout = GetVertexOutput(mesh, vertex_id, instance.LocalToWorld, groupId);
        vertices[i] = vout;
    }
    
    for (uint trig_idx = groupThreadId; trig_idx < meshlet.TriangleCount; trig_idx += NUM_MESH_SHADER_THREADS)
    {
        Meshlet::Triangle trig = mesh.DataBuffer.LoadObject<Meshlet::Triangle>(meshlet.TriangleOffset + trig_idx, mesh.MeshletTrianglesOffset);
        triangles[trig_idx] = uint3(trig.V0, trig.V1, trig.V2);
    }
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

float3 CalculateLight(Light inLight, float3 inDiffuseColor, float3 inWorldPosition, float3 inV, float3 inN)
{
    float3 L;
    float attenution = GetAttenuation(inLight, inWorldPosition, L);
    
    if (attenution <= 0.0)
        return 0.0;
        
    float NdotL = saturate(dot(inN, L));
    float3 lambert_diffuse = inDiffuseColor * INV_PI;
    lambert_diffuse = inDiffuseColor;
    
    return lambert_diffuse * NdotL * inLight.Color * inLight.Intensity * attenution;
}

float3 CalculateLighting(float3 inDiffuseColor, float3 inWorldPosition, float3 inViewVector, float3 inNormal)
{
    float3 result = 0.0;
    for (uint i = 0; i < gPassConstants.NumLights; i++)
    {
        Light light = gViewConstants.LightsBuffer[i];
        result += CalculateLight(light, inDiffuseColor, inWorldPosition, inViewVector, inNormal);
    }
    return result;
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

float4 PSMain(VertexOut inVertex) : SV_Target
{
    InstanceData instance = gViewConstants.InstancesBuffer[gInstanceConstants.Idx];
    MaterialData material = gViewConstants.MaterialsBuffer[instance.MaterialIdx];
    
    float3 color = material.BaseColorFactor.rgb;
    if (material.AlbedoTextureSRV != 0xffffffff)
    {
        Texture2D texture = ResourceDescriptorHeap[material.AlbedoTextureSRV];
        color *= texture.Sample(SamplerAnisotropicWrap, inVertex.UV).rgb;
    }
    // uint meshletIndex = inVertex.MeshletIdx;
    // float3 color = HashColor(meshletIndex);
    
    float3 V = normalize(gViewConstants.CameraPosition - inVertex.PositionWS);
    float3 N = normalize(inVertex.Normal);
    
    float3 final_color = CalculateLighting(color, inVertex.PositionWS, V, N);
    // final_color += gPassConstants.AmbientLight;
    
    return float4(color, 1.0);
}