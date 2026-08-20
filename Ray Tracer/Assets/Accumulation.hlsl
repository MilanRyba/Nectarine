struct AccumulationConstants
{
    uint FrameIndex;
    uint RayTracedImageSRV;
    uint PreviousImageSRV;
    uint CurrentImageUAV;
};
ConstantBuffer<AccumulationConstants> AccumulationCB : register(b0);

[numthreads(16, 16, 1)]
void CSMain(uint3 DTid : SV_DispatchThreadID)
{
    Texture2D ray_traced = ResourceDescriptorHeap[AccumulationCB.RayTracedImageSRV];
    Texture2D previous = ResourceDescriptorHeap[AccumulationCB.PreviousImageSRV];
    RWTexture2D<float4> current = ResourceDescriptorHeap[AccumulationCB.CurrentImageUAV];
    
    float3 ray_traced_color = ray_traced.Load(DTid).rgb;
    float3 previous_color = previous.Load(DTid).rgb;
    
    // current[DTid.xy] = float4(lerp(previous_color, ray_traced_color, 1.0 / float(AccumulationCB.FrameIndex + 1)), 1.0);
    current[DTid.xy] = float4(ray_traced_color, 1.0);
}
