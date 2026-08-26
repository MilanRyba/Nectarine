#include "Common.hlsli"

struct AccumulationConstants
{
    uint FrameIndex;
    uint RayTracedImageSRV;
    uint OutputUAV;
};
ConstantBuffer<AccumulationConstants> AccumulationCB : register(b0);

[numthreads(16, 16, 1)]
void CSMain(uint3 DTid : SV_DispatchThreadID)
{
    Texture2D ray_traced = ResourceDescriptorHeap[AccumulationCB.RayTracedImageSRV];
    RWTexture2D<float4> current = ResourceDescriptorHeap[AccumulationCB.OutputUAV];
    
    float3 ray_traced_color = ray_traced.Load(DTid).rgb;
    
    current[DTid.xy] = float4(ray_traced_color, 1.0);
}
