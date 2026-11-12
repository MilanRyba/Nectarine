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
};

struct InstanceConstants
{
    uint Idx;
};

struct PassConstants
{
    uint GridTextureSRV;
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

VertexOut BasicVS(uint vertexId : SV_VertexID)
{
    StructuredBuffer<InstanceData> instances_buffer = ResourceDescriptorHeap[gViewConstants.InstancesBufferSRV];
    StructuredBuffer<MeshData> meshes_buffer = ResourceDescriptorHeap[gViewConstants.MeshesBufferSRV];

    InstanceData instance = instances_buffer[gInstanceConstants.Idx];
    MeshData mesh = meshes_buffer[instance.MeshIdx];



    ByteAddressBuffer vertex_buffer = ResourceDescriptorHeap[mesh.BufferSRV];

    uint vertex_id = vertexId - 1;
    float3 positionLS = vertex_buffer.Load<float3>(mesh.PositionsOffset + vertex_id * sizeof(float3));

    VertexOut vout;
    float4 positionWS = mul(instance.LocalToWorld, float4(positionLS, 1.0));
    vout.PositionWS = positionWS.xyz;
    vout.PositionH = mul(gViewConstants.WorldToClip, positionWS);
    
    vout.UV = vertex_buffer.Load<float2>(mesh.UVsOffset + vertex_id * sizeof(float2));
    vout.Normal = vertex_buffer.Load<float3>(mesh.NormalsOffset + vertex_id * sizeof(float3));
    
	return vout;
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
    StructuredBuffer<Light> lights_buffer = ResourceDescriptorHeap[gViewConstants.LightsBufferSRV];

    float3 result = 0.0;
    for (uint i = 0; i < gPassConstants.NumLights; i++)
    {
        Light light = lights_buffer[i];
        result += CalculateLight(light, inDiffuseColor, inWorldPosition, inViewVector, inNormal);
    }
    return result;
}

float4 BasicPS(VertexOut inVertex) : SV_Target
{
    Texture2D texture = ResourceDescriptorHeap[gPassConstants.GridTextureSRV];
    float4 color = texture.Sample(SamplerAnisotropicWrap, inVertex.UV);
    
    float3 V = normalize(gViewConstants.CameraPosition - inVertex.PositionWS);
    float3 N = normalize(inVertex.Normal);
    
    float3 final_color = CalculateLighting(color.rgb, inVertex.PositionWS, V, N);
    // final_color += gPassConstants.AmbientLight;
    
    return float4(final_color, 1.0);
}