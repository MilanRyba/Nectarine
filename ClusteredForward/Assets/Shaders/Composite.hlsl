#include "Samplers.hlsli"
#include "Common.hlsli"

#include "GT7.hlsli"

struct Constants
{
    uint InputSRV;
    uint OutputUAV;
    float Exposure;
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

[numthreads(16, 16, 1)]
void CSMain(ComputeShaderInput inInput)
{
    Texture2D source = ResourceDescriptorHeap[ConstantsCB.InputSRV];
    RWTexture2D<float4> dest = ResourceDescriptorHeap[ConstantsCB.OutputUAV];
   
    uint width, height;
    dest.GetDimensions(width, height);
    float2 uv = TexelToUV(inInput.DispatchThreadID.xy, float2(1.0 / width, 1.0 / height));
    
    float3 color = source.SampleLevel(SamplerPointClamp, uv, 0.0).rgb;
    
    color = GT7Tonemap(color * ConstantsCB.Exposure);
    
    dest[inInput.DispatchThreadID.xy] = float4(LinearToSRGB(color), 1.0);
}