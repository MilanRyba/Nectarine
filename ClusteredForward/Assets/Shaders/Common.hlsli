#ifndef __COMMON_HLSLI__
#define __COMMON_HLSLI__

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

#endif // __COMMON_HLSLI__
