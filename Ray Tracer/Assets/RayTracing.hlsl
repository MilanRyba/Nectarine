// #include "Common.hlsli"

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

struct FrameConstants
{
    float2 Resolution;    // Viewport resolution in pixels
    float2 ResolutionInv; // (1 / Resolution)
    float Time;
    uint OutputUAV;
};

ConstantBuffer<FrameConstants> FrameCB : register(b0);

[numthreads(16, 16, 1)]
void CSMain(ComputeShaderInput inInput)
{
    float2 uv = TexelToUV(inInput.DispatchThreadID.xy, FrameCB.ResolutionInv);
    
    // Example code from Shadertoy
    float3 color = 0.5 + 0.5 * cos(FrameCB.Time + uv.xyx + float3(0, 2, 4));
    
    RWTexture2D<float4> dest = ResourceDescriptorHeap[FrameCB.OutputUAV];
    dest[inInput.DispatchThreadID.xy] = float4(color, 1.0);
}