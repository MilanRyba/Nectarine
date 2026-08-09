#include "SharedWithShaders.h"

SamplerState sAnisoWrap : register(s0, space0);

struct VertexIn
{
    float3 PositionL : POSITION;
    float2 UV : UV;
    float3 Normal : NORMAL;
    float3 Tangent : TANGENT;
};

struct VertexOut
{
    float4 PositionH : SV_POSITION;
    float3 PositionWS : POSITION_WS;
    float2 UV : UV;
    float3 Normal : NORMAL;
};

struct ObjectConstants
{
    float4x4 World;
};

#define MAX_NUMBER_OF_LIGHTS 16
#define LIGHT_TYPE_DIRECTIONAL 0
#define LIGHT_TYPE_POINT 1
#define LIGHT_TYPE_SPOT 2

struct PassConstants
{
    float4x4 ViewProj;
    
	float3 CameraPosition;
    uint GridTextureSRV;
    
    float3 AmbientLight;
    uint NumLights;

    Light Lights[MAX_NUMBER_OF_LIGHTS];
};

ConstantBuffer<ObjectConstants> gObjConstants : register(b0);
ConstantBuffer<PassConstants> gPassConstants : register(b1);

VertexOut BasicVS(VertexIn inVertex)
{
    VertexOut vout;
    
    float4 positionWS = mul(gObjConstants.World, float4(inVertex.PositionL, 1.0));
    vout.PositionWS = positionWS.xyz;
    vout.PositionH = mul(gPassConstants.ViewProj, positionWS);
    
    vout.UV = inVertex.UV;
    
    // TODO: Transform normal
    vout.Normal = inVertex.Normal;
    
	return vout;
}

float Square(float inV)
{
    return inV * inV;
}

float Pow4(float inV)
{
    return (inV * inV) * (inV * inV);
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
        Light light = gPassConstants.Lights[i];
        result += CalculateLight(light, inDiffuseColor, inWorldPosition, inViewVector, inNormal);
    }
    return result;
}

float4 BasicPS(VertexOut inVertex) : SV_Target
{
    // Texture2D texture = ResourceDescriptorHeap[gPassConstants.GridTextureSRV];
    // float4 color = texture.Sample(sAnisoWrap, inVertex.UV);
    float4 color = 1.0;
    
    float3 V = normalize(gPassConstants.CameraPosition - inVertex.PositionWS);
    float3 N = normalize(inVertex.Normal);
    
    float3 final_color = CalculateLighting(color.rgb, inVertex.PositionWS, V, N);
    // final_color += gPassConstants.AmbientLight;
    
    return float4(final_color, 1.0);
}