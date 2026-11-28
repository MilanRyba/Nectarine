#pragma once

#include "Common.hlsli"
#include "Constants.hlsli"

#define DIFFUSE_LAMBERT 0
#define DIFFUSE_BURLEY 1

#define BRDF_DIFFUSE DIFFUSE_BURLEY

float3 F_Schlick(const float3 inF0, float inF90, float inVoH)
{
    // Schlick 1994, "An Inexpensive BRDF Model for Physically-Based Rendering"
    return inF0 + (inF90 - inF0) * Pow5(1.0 - inVoH);
}

float3 F_Schlick(const float3 inF0, float inVoH)
{
    float f = pow(1.0 - inVoH, 5.0);
    return f + inF0 * (1.0 - f);
}

float F_Schlick(float inF0, float inF90, float inVoH)
{
    return inF0 + (inF90 - inF0) * Pow5(1.0 - inVoH);
}

float Fd_Lambert()
{
    return 1.0 / Pi;
}

// Burley 2012, "Physically-Based Shading at Disney"
float Fd_Burley(float inRoughness, float inNoV, float inNoL, float inLoH)
{
    float f90 = 0.5 + 2.0 * inRoughness * inLoH * inLoH;
    float light_scatter = F_Schlick(1.0, f90, inNoL);
    float view_scatter = F_Schlick(1.0, f90, inNoV);
    return light_scatter * view_scatter * (1.0 / Pi);
}

float Diffuse(float inRoughness, float inNoV, float inNoL, float inLoH)
{
#if BRDF_DIFFUSE == DIFFUSE_LAMBERT
    return Fd_Lambert();
#elif BRDF_DIFFUSE == DIFFUSE_BURLEY
    return Fd_Burley(inRoughness, inNoV, inNoL, inLoH);
#endif
}
