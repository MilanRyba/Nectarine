#include "Samplers.hlsli"

struct Constants
{
    float4 TintColor;

    uint InputSRV;
    uint OutputUAV;
    bool FastSRGB;
};

ConstantBuffer<Constants> ConstantsCB : register(b0);

// TODO: Add comments
struct ComputeShaderInput
{
    uint3 GroupID          : SV_GroupID;
    uint3 GroupThreadID    : SV_GroupThreadID;
    uint3 DispatchThreadID : SV_DispatchThreadID;
    uint GroupIndex        : SV_GroupIndex;
};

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

// SRGB Transfer functions
// Fast variants: https://chilliant.blogspot.com/2012/08/srgb-approximations-for-hlsl.html
float3 SRGBToLinear(float3 inColor)
{
    if (ConstantsCB.FastSRGB)
        return inColor * (inColor * (inColor * 0.305306011 + 0.682171111) + 0.012522878);
    
    float3 sRGBLo = inColor / 12.92;
    float3 sRGBHi = pow((inColor + 0.055) / 1.055, 2.4);
    float3 sRGB = float3(inColor.r > 0.04045 ? sRGBHi.r : sRGBLo.r, 
                         inColor.g > 0.04045 ? sRGBHi.g : sRGBLo.g, 
                         inColor.b > 0.04045 ? sRGBHi.b : sRGBLo.b);
    return sRGB;
}

float3 LinearToSRGB(float3 inColor)
{
    if (ConstantsCB.FastSRGB)
        return max(1.055 * pow(inColor, 0.416666667) - 0.055, 0);
    
    float3 sRGBLo = inColor * 12.92;
    float3 sRGBHi = 1.055 * pow(inColor, 1.0 / 2.4) - 0.055;
    float3 sRGB = float3(inColor.r > 0.0031308 ? sRGBHi.r : sRGBLo.r, 
                         inColor.g > 0.0031308 ? sRGBHi.g : sRGBLo.g, 
                         inColor.b > 0.0031308 ? sRGBHi.b : sRGBLo.b);
    return sRGB;
}

[numthreads(16, 16, 1)]
void CSMain(ComputeShaderInput inInput)
{
    Texture2D source = ResourceDescriptorHeap[ConstantsCB.InputSRV];
    RWTexture2D<float4> dest = ResourceDescriptorHeap[ConstantsCB.OutputUAV];
   
    uint width, height;
    dest.GetDimensions(width, height);
    float2 uv = TexelToUV(inInput.DispatchThreadID.xy, float2(1.0 / width, 1.0 / height));
    
    float3 color = ConstantsCB.TintColor.rgb * source.SampleLevel(PointClamp, uv, 0.0).rgb;
    
    dest[inInput.DispatchThreadID.xy] = float4(LinearToSRGB(color), 1.0);
}