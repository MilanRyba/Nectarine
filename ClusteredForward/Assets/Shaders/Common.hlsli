#ifndef __COMMON_HLSLI__
#define __COMMON_HLSLI__

struct DispatchArguments
{
    uint ThreadGroupCountX;
    uint ThreadGroupCountY;
    uint ThreadGroupCountZ;
};

struct ComputeShaderInput
{
    uint3 GroupID          : SV_GroupID;           // 3D index of the thread group in the dispatch.
    uint3 GroupThreadID    : SV_GroupThreadID;     // 3D index of local thread ID in a thread group.
    uint3 DispatchThreadID : SV_DispatchThreadID;  // 3D index of global thread ID in the dispatch.
    uint GroupIndex        : SV_GroupIndex;        // Flattened local index of the thread within a thread group.
};

struct AABB
{
    // TODO: This can probably be a float3
    float4 Min;
    float4 Max;
};

bool SphereAABBIntersection(float3 sphereCenter, float sphereRadius, float3 aabbMin, float3 aabbMax)
{
    // Find the closest point on the box to the center of the sphere
    float3 closestPoint = clamp(sphereCenter, aabbMin, aabbMax);

    // Compare the squared distance of that point to the center of the sphere against the squared radius
    float3 difference = sphereCenter - closestPoint;
    float distanceSquared = dot(difference, difference);
    return distanceSquared <= sphereRadius * sphereRadius;
}

float3 RayFromOriginIntersectZ(float3 inDirection, float inZ)
{
    const float3 Normal = float3(0, 0, 1);
    float t = inZ / dot(inDirection, Normal);
    return t * inDirection;
}

float Square(float inV)
{
    return inV * inV;
}

float Pow4(float inV)
{
    return (inV * inV) * (inV * inV);
}

float Pow5(float inV)
{
    return (inV * inV) * (inV * inV) * inV;
}

// Returns [0, 1] UV coordinates.
// inTexel - Integer pixel coordinate.
// inTexelSize - (1 / number of pixels) in each dimension.
float2 TexelToUV(uint2 inTexel, float2 inTexelSize)
{
    return ((float2) inTexel + 0.5f) * inTexelSize;
}

// Returns [0, 1] UV coordinates.
// inTexel - Integer pixel coordinate.
// inTexelSize - (1 / number of pixels) in each dimension.
float3 TexelToUV(uint3 inTexel, float3 inTexelSize)
{
    return ((float3) inTexel + 0.5f) * inTexelSize;
}

uint Flatten2D(uint2 inCoords, uint inDimensionsX)
{
    return inCoords.x + inCoords.y * inDimensionsX.x;
}

uint Flatten3D(uint3 inCoords, uint2 inDimensionsXY)
{
    return inCoords.x + (inCoords.y * inDimensionsXY.x) + (inCoords.z * inDimensionsXY.x * inDimensionsXY.y);
}

uint3 Unflatten3D(uint inIdx, uint2 inDimensionsXY)
{
    uint3 coords;
    coords.z = inIdx / (inDimensionsXY.x * inDimensionsXY.y);
    inIdx -= (coords.z * inDimensionsXY.x * inDimensionsXY.y);
    coords.y = inIdx / inDimensionsXY.x;
    coords.x = inIdx % inDimensionsXY.x;
    return coords;
}

// SRGB Transfer functions
// Fast variants: https://chilliant.blogspot.com/2012/08/srgb-approximations-for-hlsl.html
float3 SRGBToLinear(float3 inColor)
{
#if USE_FAST_SRGB
    return inColor * (inColor * (inColor * 0.305306011 + 0.682171111) + 0.012522878);
#else
    float3 linearRGBLo = inColor / 12.92;
    float3 linearRGBHi = pow((inColor + 0.055) / 1.055, 2.4);
    float3 linearRGB = float3(inColor.r > 0.04045 ? linearRGBHi.r : linearRGBLo.r,
                              inColor.g > 0.04045 ? linearRGBHi.g : linearRGBLo.g,
                              inColor.b > 0.04045 ? linearRGBHi.b : linearRGBLo.b);
    return linearRGB;
#endif
}

float3 LinearToSRGB(float3 inColor)
{
#if USE_FAST_SRGB
    return max(1.055 * pow(inColor, 0.416666667) - 0.055, 0);
#else
    float3 sRGBLo = inColor * 12.92;
    float3 sRGBHi = 1.055 * pow(inColor, 1.0 / 2.4) - 0.055;
    float3 sRGB = float3(inColor.r > 0.0031308 ? sRGBHi.r : sRGBLo.r,
                         inColor.g > 0.0031308 ? sRGBHi.g : sRGBLo.g,
                         inColor.b > 0.0031308 ? sRGBHi.b : sRGBLo.b);
    return sRGB;
#endif
}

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

#define InverseLerpFuncionDef(DATA_TYPE) \
    DATA_TYPE InverseLerp(DATA_TYPE inValue, DATA_TYPE inMin, DATA_TYPE inMax) \
    { \
        return (inValue - inMin) / (inMax - inMin); \
    }

InverseLerpFuncionDef(float)
InverseLerpFuncionDef(float2)
InverseLerpFuncionDef(float3)
InverseLerpFuncionDef(float4)

// Maps a value from one range to another
float Remap(float inValue, float inOldMin, float inOldMax, float inMin, float inMax)
{
    return inMin + (((inValue - inOldMin) / (inOldMax - inOldMin)) * (inMax - inMin));
}

// TODO: Add documentation of how this works, because I believe I added this 
// because mod in HLSL is different than mod GLSL
#define ModFuncionDef(DATA_TYPE) \
    DATA_TYPE mod(DATA_TYPE inX, DATA_TYPE inY) \
    { \
        return inX - inY * floor(inX / inY); \
    }

ModFuncionDef(float)
ModFuncionDef(float2)
ModFuncionDef(float3)
ModFuncionDef(float4)

// Convert device depth to a linear view space depth.
float LinearizeDepth(float inDeviceDepth, float inNearPlane, float inFarPlane)
{
    return (inNearPlane * inFarPlane) / (inFarPlane - inDeviceDepth * (inFarPlane - inNearPlane));
}

// Convert clip space coordinates to view space, where
// X, Y are [-1, 1], 
// Z is [0, 1], where 0 -> near plane, 1 -> far plane, 
// W is 1.
float4 ClipToView(float4 inClipCoords, float4x4 inProjectionInv)
{
    float4 view = mul(inProjectionInv, inClipCoords);
    return view / view.w;
}

// Convert screen space coordinates [0, width/height] to view space.
float4 ScreenToView(float4 inScreenCoords, float2 inScreenDimensionsInv, float4x4 inProjectionInv)
{
    // Convert X and Y coords to [0, 1]
    float2 uv = inScreenCoords.xy * inScreenDimensionsInv;
    
    return ClipToView(float4(float2(uv.x, 1.0 - uv.y) * 2.0 - 1.0, inScreenCoords.z, inScreenCoords.w), inProjectionInv);
}

float3 IdToColor(uint inId)
{
    uint hash = inId;

    hash ^= hash >> 16;
    hash *= 0x7feb352d;
    hash ^= hash >> 15;
    hash *= 0x846ca68b;
    hash ^= hash >> 16;

    return float3((hash & 0xFF), ((hash >> 8) & 0xFF), ((hash >> 16) & 0xFF)) / 255.0;
}

#endif // __COMMON_HLSLI__
