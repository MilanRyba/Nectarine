#pragma once
#include "SharedWithShaders.h"
#include "Random.hlsli"
#include "GT7.hlsli"

struct ComputeShaderInput
{
    uint3 GroupID : SV_GroupID;
    uint3 GroupThreadID : SV_GroupThreadID;
    uint3 DispatchThreadID : SV_DispatchThreadID;
    uint GroupIndex : SV_GroupIndex;
};

// Returns [0, 1] UV coordinates.
// inTexel - Integer pixel coordinate.
// inTexelSize - (1 / number of pixels) in each dimension.
float2 TexelToUV(uint2 inTexel, float2 inTexelSize)
{
    return ((float2) inTexel + 0.5f) * inTexelSize;
}

// Standard static samplers that are part of every root signature (see RootSignature::Bake())
SamplerState LinearWrap : register(s0, space0);
SamplerState LinearClamp : register(s1, space0);
SamplerState LinearBorder : register(s2, space0);

SamplerState PointWrap : register(s3, space0);
SamplerState PointClamp : register(s4, space0);
SamplerState PointBorder : register(s5, space0);

SamplerState AnisotropicWrap : register(s6, space0);
SamplerState AnisotropicClamp : register(s7, space0);
SamplerState AnisotropicBorder : register(s8, space0);


float3 LinearToSRGB(float3 inColor)
{
    // if (ConstantsCB.FastSRGB)
    //     return max(1.055 * pow(inColor, 0.416666667) - 0.055, 0);
    
    float3 sRGBLo = inColor * 12.92;
    float3 sRGBHi = 1.055 * pow(inColor, 1.0 / 2.4) - 0.055;
    float3 sRGB = float3(inColor.r > 0.0031308 ? sRGBHi.r : sRGBLo.r,
                         inColor.g > 0.0031308 ? sRGBHi.g : sRGBLo.g,
                         inColor.b > 0.0031308 ? sRGBHi.b : sRGBLo.b);
    return sRGB;
}

// TONEMAPPING ===========================

// ACES tone mapping curve fit to go from HDR to LDR
// https://knarkowicz.wordpress.com/2016/01/06/aces-filmic-tone-mapping-curve/
float3 ACESFilm(float3 inColor)
{
    float a = 2.51;
    float b = 0.03;
    float c = 2.43;
    float d = 0.59;
    float e = 0.14;
    return saturate((inColor * (a * inColor + b)) / (inColor * (c * inColor + d) + e));
}

struct Ray
{
    float3 mOrigin;
    float3 mDirection;
    
    float3 At(float inT)
    {
        return mOrigin + mDirection * inT;
    }
};

Ray GetCameraRay(float2 inUV, float3 inCameraPosition, float4x4 inProjInv, float4x4 inViewInv)
{
    Ray ray;
    ray.mOrigin = inCameraPosition;
    ray.mDirection = mul(inProjInv, float4(inUV * 2.0 - 1.0, 0.0f, 1.0f)).xyz;
    ray.mDirection = mul(inViewInv, float4(ray.mDirection, 0.0f)).xyz;
    ray.mDirection = normalize(ray.mDirection);
    return ray;
}

struct HitInfo
{
    float3 mPosition; // Position where ray hit something.
    float3 mNormal; // Normal at the hit position. Points against the ray.
    float mT; // Distance along ray where the hit occurred.
    bool mFrontFace; // Did ray hit the surface from outside or inside.
    bool DidHit;
    uint MaterialIdx;
    
    // Set the hit info normal vector.
    // inOutwardNormal is assumed to have unit length.
    void SetFaceNormal(Ray inRay, float3 inOutwardNormal)
    {
        mFrontFace = dot(inRay.mDirection, inOutwardNormal) < 0.0;
        mNormal = mFrontFace ? inOutwardNormal : -inOutwardNormal;
    }
};

struct RayCastResult
{
    // Distance to the near intersection. If mInside is true, then mT0 is 0.0.
    float mT0;
    
    // Distance to the far intersection. Use this if mInside is true.
    float mT1;
    
    // Is the ray origin inside the object.
    bool mInside;
};

// Test for ray-sphere intersection. Returns true if there is at least one intersection.
// If ray origin is inside the sphere, mInside is set to true and mT0 will be 0.
// Properpties of outResult are not set if there was no hit.
bool RaySphereIntersection(Ray inRay, Sphere inSphere, out RayCastResult outResult)
{
    float3 of = inRay.mOrigin - inSphere.mCenter;
    const float a = 1.0;
    float b = 2.0 * dot(of, inRay.mDirection);
    float c = dot(of, of) - inSphere.mRadius * inSphere.mRadius;
    float discriminant = b * b - 4.0 * a * c;
    
    // If discriminant is negative there is no hit
    if (discriminant < 0.0)
        return false;
    
    // Calculate t0 and t1. If didiscriminant is 0, then t0 = t1.
    discriminant = sqrt(discriminant);
    outResult.mT0 = (-b - discriminant) / (2.0 * a);
    outResult.mT1 = (-b + discriminant) / (2.0 * a);
    outResult.mInside = false;
    
    if (outResult.mT0 < 0.0)
    {
        // T0 and T1 are both negative -> sphere is behind ray origin
        if (outResult.mT1 < 0.0)
            return false;
        
        outResult.mInside = true;
        outResult.mT0 = 0.0;
    }
    
    return true;
}

// Calculate the intersection of a ray with a triangle using Möller–Trumbore algorithm
// Thanks to https://stackoverflow.com/a/42752998
HitInfo RayTriangleIntersection(Ray inRay, Triangle inTriangle)
{
    float3 edgeAB = inTriangle.mB - inTriangle.mA;
    float3 edgeAC = inTriangle.mC - inTriangle.mA;
    float3 normalVector = cross(edgeAB, edgeAC);
    float3 ao = inRay.mOrigin - inTriangle.mA;
    float3 dao = cross(ao, inRay.mDirection);

    float determinant = -dot(inRay.mDirection, normalVector);
    float invDet = 1 / determinant;
				
    // Calculate dst to triangle & barycentric coordinates of intersection point
    float dst = dot(ao, normalVector) * invDet;
    float u = dot(edgeAC, dao) * invDet;
    float v = -dot(edgeAB, dao) * invDet;
    float w = 1 - u - v;
				
    // Initialize hit info
    HitInfo hitInfo;
    hitInfo.DidHit = determinant >= 1E-6 && dst >= 0 && u >= 0 && v >= 0 && w >= 0;
    hitInfo.mPosition = inRay.mOrigin + inRay.mDirection * dst;
    hitInfo.mNormal = normalize(inTriangle.mNormalA * w + inTriangle.mNormalB * u + inTriangle.mNormalC * v);
    hitInfo.mT = dst;
    hitInfo.MaterialIdx = inTriangle.mMaterialIdx;
    return hitInfo;
}
