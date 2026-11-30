#pragma once

#include "Common.hlsli"
#include "Constants.hlsli"

#define DIFFUSE_LAMBERT 0
#define DIFFUSE_BURLEY 1
#define DIFFUSE_FROSTBITE 2

// #define BRDF_DIFFUSE DIFFUSE_LAMBERT

float D_GGX(float inRoughness, float inNoH)
{
    // Walter et al. 2007, "Microfacet Models for Refraction through Rough Surfaces"
    float alpha2 = inRoughness * inRoughness;
    float f = (inNoH * alpha2 - inNoH) * inNoH + 1.0;
    return alpha2 / (Pi * f * f);
}

float V_SmithGGXCorrelated(float inRoughness, float inNoL, float inNoV)
{
    // Heitz 2014, "Understanding the Masking-Shadowing Function in Microfacet-Based BRDFs"
    
    // Original formulation of G_SmithGGX Correlated
    // lambda_v = ( -1 + sqrt ( alphaG2 * (1 - NdotL2 ) / NdotL2 + 1)) * 0.5 f;
    // lambda_l = ( -1 + sqrt ( alphaG2 * (1 - NdotV2 ) / NdotV2 + 1)) * 0.5 f;
    // G_SmithGGXCorrelated = 1 / (1 + lambda_v + lambda_l );
    // V_SmithGGXCorrelated = G_SmithGGXCorrelated / (4.0 f * NdotL * NdotV );
    
    // This is the optimized version
    
    float alphaG2 = inRoughness * inRoughness;
    // Caution : the " inNoL *" and " inNoV *" are explicitely inversed , this is not a mistake .
    
    float Lambda_GGXV = inNoL * sqrt((-inNoV * alphaG2 + inNoV) * inNoV + alphaG2);
    float Lambda_GGXL = inNoV * sqrt((-inNoL * alphaG2 + inNoL) * inNoL + alphaG2);
    
    return 0.5 / (Lambda_GGXV + Lambda_GGXL);
}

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



float Distribution(float inRoughness, float inNoH)
{
    return D_GGX(inRoughness, inNoH);
}

float Visibility(float inRoughness, float inNoV, float inNoL)
{
    return V_SmithGGXCorrelated(inRoughness, inNoV, inNoL);
}

float3 Fresnel(const float3 inF0, float inLoH)
{
    // TODO: Look closer at the Fresnel term
    float f90 = saturate(dot(inF0, 50.0 * 0.33));
    return F_Schlick(inF0, f90, inLoH);
}

// ----------------------------------------------
// Diffuse BRDF                                  
// ----------------------------------------------

float Fd_Lambert()
{
    return 1.0 / Pi;
}

float Fd_Burley(float inRoughness, float inNoV, float inNoL, float inLoH)
{
    // Burley 2012, "Physically-Based Shading at Disney"
    float f90 = 0.5 + 2.0 * inRoughness * inLoH * inLoH;
    float light_scatter = F_Schlick(1.0, f90, inNoL);
    float view_scatter = F_Schlick(1.0, f90, inNoV);
    return light_scatter * view_scatter * (1.0 / Pi);
}

float Fd_Frostbite(float inRoughness, float inNoV, float inNoL, float inLoH)
{
    // Sébastien Lagarde & Charles de Rousiers 2014, "Moving Frostbite to Physically Based Rendering"
    // https://seblagarde.wordpress.com/wp-content/uploads/2015/07/course_notes_moving_frostbite_to_pbr_v32.pdf
    float energy_bias = lerp(0.0, 0.5, inRoughness);
    float energy_factor = lerp(1.0, 1.0 / 1.51, inRoughness);
    float f90 = energy_bias + 2.0 * inLoH * inLoH * inRoughness;
    float light_scatter = F_Schlick(1.0, f90, inNoL);
    float view_scatter = F_Schlick(1.0, f90, inNoV);
    return light_scatter * view_scatter * energy_factor * (1.0 / Pi);
}

float Diffuse(float inRoughness, float inNoV, float inNoL, float inLoH)
{
    if (gPassConstants.BRDF_DIFFUSE == DIFFUSE_LAMBERT)
        return Fd_Lambert();
    else if (gPassConstants.BRDF_DIFFUSE == DIFFUSE_BURLEY)
        return Fd_Burley(inRoughness, inNoV, inNoL, inLoH);
    else if (gPassConstants.BRDF_DIFFUSE == DIFFUSE_FROSTBITE)
        return Fd_Frostbite(inRoughness, inNoV, inNoL, inLoH);

    return 0.0;
}
