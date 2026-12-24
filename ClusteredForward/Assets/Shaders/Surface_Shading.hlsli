#pragma once

#include "Surface_BRDF.hlsli"
#include "CommonGetters.hlsli"
#include "Common.hlsli"

// Data describing the material's properties as computed by the user's materialcode.
struct MaterialInputs
{
    float4 BaseColor;
    float3 Normal;
    float Roughness;
    float Metalness;
    float Reflectance;
};

// Global shading parameters used to calculate lighting
struct ShadingParams
{
    float3 WorldPosition;     // Position of the fragment in world space.
    float3 View;              // Normalized vector from the fragment to camera.
    float3 Normal;            // Normalized normal in world space.
    float3 GeometricNormal;   // Normalized geometric normal in world space.
    float3 Reflected;         // Normalized reflection of view about normal.
    float NoV;                // dot(Normal, View). 0 <= Nov <= 1.
    
    uint FroxelIdx;
};
static ShadingParams Shading;

// Parameters required to shade the current pixel. See GetSurfaceParams().
struct SurfaceParams
{
    float3 DiffuseColor;
    float3 F0;
    float PerceptualRoughness;
    float Roughness;
    // float3 EnergyCompensation;
};

struct LightParams
{
    float4 ColorIntensity; // RGB - Color, A - Intensity
    float3 L;              // Normalized vector from fragment position to light
    float Attenuation;
    float3 WorldPosition;  // Position of the (point/spot) light in world space.
    float NoL;             // Dot product between normal and light direction
    float3 Direction;      // Light direction
};

float3 SpecularLobe(const SurfaceParams inSurface, const LightParams inLight, const float3 inH, 
                    float inNoV, float inNoL, float inNoH, float inLoH)
{
    float D = Distribution(inSurface.Roughness, inNoH);
    float V = Visibility(inSurface.Roughness, inNoV, inNoL);
    float3 F = Fresnel(inSurface.F0, inLoH);
    return D * V * F;
}

float3 DiffuseLobe(const SurfaceParams inSurface, float inNoV, float inNoL, float inLoH)
{
    return inSurface.DiffuseColor * Diffuse(inSurface.Roughness, inNoV, inNoL, inLoH);
}

float3 SurfaceShading(const SurfaceParams inSurface, const LightParams inLight)
{
    float3 H = normalize(Shading.View + inLight.L);
    
    float NoV = Shading.NoV;
    float NoL = inLight.NoL;
    float NoH = saturate(dot(Shading.Normal, H));
    float LoH = saturate(dot(inLight.L, H));
    
    float3 Fd = DiffuseLobe(inSurface, NoV, NoL, LoH);
    float3 Fr = SpecularLobe(inSurface, inLight, H, NoV, NoL, NoH, LoH);
    
    float3 color = Fd + Fr;
    
    return (color * inLight.ColorIntensity.rgb) * (inLight.ColorIntensity.w * inLight.Attenuation * NoL);
}

// https://blog.selfshadow.com/publications/s2013-shading-course/karis/s2013_pbs_epic_notes_v2.pdf
float GetDistanceAttenuation(const float3 inPosToLight, float inRadius)
{
    float distance_squared = dot(inPosToLight, inPosToLight);
    float attenuation = Square(saturate(1.0 - Square(distance_squared * Square(rcp(inRadius)))));
    // Assume a punctual light occupies a volume of 1cm 
    // to avoid a division by 0 when the light is close to a surface
    attenuation *= 1.0 / max(distance_squared, 1e-4);
    return attenuation;
}

float GetAngleAttenuation()
{
    return 0.0;
}

LightParams GetLightParams(Light inLight)
{
    float3 pos_to_light = inLight.Position - Shading.WorldPosition;
    
    LightParams light;
    light.ColorIntensity.rgb = inLight.Color;
    light.ColorIntensity.a = inLight.Intensity;
    light.L = normalize(pos_to_light);
    light.Attenuation = GetDistanceAttenuation(pos_to_light, inLight.Range);
    light.WorldPosition = inLight.Position;
    light.Direction = light.Direction;
    light.NoL = saturate(dot(Shading.Normal, light.L));
    
    // if (inLight.Type == SPOT_LIGHT)
    // {
    //     light.Attenuation = GetAngleAttenuation();
    // 
    // }

    return light;
}

void EvaluatePunctualLights(const SurfaceParams inSurface, inout float3 outColor)
{
    StructuredBuffer<uint> FroxelLightCount = ResourceDescriptorHeap[cPass.FroxelLightCountSRV];
    uint num_lights = FroxelLightCount[Shading.FroxelIdx];
    
    uint froxel_offset = Shading.FroxelIdx * 64; // 64 is the maximum number of lights per froxel
    StructuredBuffer<uint> FroxelLightIndices = ResourceDescriptorHeap[cPass.FroxelLightIndicesSRV];
    
    for (uint i = froxel_offset; i < froxel_offset + num_lights; i++)
    {
        uint light_idx = FroxelLightIndices[i];
        LightParams light = GetLightParams(GetLight(light_idx));
    
        if (light.Attenuation <= 0.0 || light.NoL <= 0.0)
            continue;
        
        outColor += SurfaceShading(inSurface, light);
    }
    
    // for (uint i = 0; i < GetNumLights(); i++)
    // {
    //     LightParams light = GetLightParams(GetLight(i));
    // 
    //     if (light.Attenuation <= 0.0 || light.NoL <= 0.0)
    //         continue;
    //     
    //     outColor += SurfaceShading(inSurface, light);
    // }
    
    if (num_lights > 0u && cPass.EnableFroxelViz != 0)
    {
        const float3 debugColors[17] =
        {
            float3(0.0, 0.0, 0.0), // black
            float3(0.0, 0.0, 0.1647), // darkest blue
            float3(0.0, 0.0, 0.3647), // darker blue
            float3(0.0, 0.0, 0.6647), // dark blue
            float3(0.0, 0.0, 0.9647), // blue
            float3(0.0, 0.9255, 0.9255), // cyan
            float3(0.0, 0.5647, 0.0), // dark green
            float3(0.0, 0.7843, 0.0), // green
            float3(1.0, 1.0, 0.0), // yellow
            float3(0.90588, 0.75294, 0.0), // yellow-orange
            float3(1.0, 0.5647, 0.0), // orange
            float3(1.0, 0.0, 0.0), // bright red
            float3(0.8392, 0.0, 0.0), // red
            float3(1.0, 0.0, 1.0), // magenta
            float3(0.6, 0.3333, 0.7882), // purple
            float3(1.0, 1.0, 1.0), // white
            float3(1.0, 1.0, 1.0) // white
        };
        outColor = lerp(outColor, debugColors[clamp(num_lights, 0u, 16u)], 0.7);
    }
}

void EvaluateDirectionalLight(const SurfaceParams inSurface, inout float3 outColor)
{
    LightParams light;
    light.ColorIntensity.rgb = cFrame.LightColor;
    light.ColorIntensity.a = cFrame.LightIntensity;
    light.L = cFrame.LightDirection;
    light.Attenuation = 1.0;
    light.NoL = saturate(dot(Shading.Normal, light.L));

    if (light.NoL <= 0.0)
        return;
    
    outColor += SurfaceShading(inSurface, light);
}

//=================

#define MIN_PERCEPTUAL_ROUGHNESS 0.045
#define MIN_ROUGHNESS            0.002025

#define MIN_N_DOT_V 1e-4

float ClampNoV(float inNoV)
{
    // Neubelt and Pettineo 2013, "Crafting a Next-gen Material Pipeline for The Order: 1886"
    return max(inNoV, MIN_N_DOT_V);
}

float3 ComputeDiffuseColor(const float4 inBaseColor, float inMetallic)
{
    return inBaseColor.rgb * (1.0 - inMetallic);
}

float3 ComputeF0(const float4 inBaseColor, float inMetallic, float inReflectance)
{
    return inBaseColor.rgb * inMetallic + (inReflectance * (1.0 - inMetallic));
}

float ComputeDielectricF0(float inReflectance)
{
    return 0.16 * inReflectance * inReflectance;
}

float PerceptualRoughnessToRoughness(float inPerceptualRoughness)
{
    return inPerceptualRoughness * inPerceptualRoughness;
}


// Compute all parameters required to shade the current pixel.
// These parameters are derived from the MaterialInputs structure computed by the user's materialcode.
// (That is the 'shader graph' part)
void GetSurfaceParams(const MaterialInputs inMaterial, out SurfaceParams outSurface)
{
    outSurface.DiffuseColor = ComputeDiffuseColor(inMaterial.BaseColor, inMaterial.Metalness);
    
    // Assumes an interface from air to an IOR of 1.5 for dielectrics
    float reflectance = ComputeDielectricF0(inMaterial.Reflectance);
    outSurface.F0 = ComputeF0(inMaterial.BaseColor, inMaterial.Metalness, reflectance);
    
    outSurface.PerceptualRoughness = clamp(inMaterial.Roughness, MIN_PERCEPTUAL_ROUGHNESS, 1.0);
    outSurface.Roughness = PerceptualRoughnessToRoughness(outSurface.PerceptualRoughness);
}

// Evaluate lit materials
float4 EvaluateMaterial(const MaterialInputs inMaterial)
{
    SurfaceParams surface;
    GetSurfaceParams(inMaterial, surface);
    
    float3 color = 0.0;
    EvaluateDirectionalLight(surface, color);
    EvaluatePunctualLights(surface, color);
    
    return float4(color, 1.0);
}
