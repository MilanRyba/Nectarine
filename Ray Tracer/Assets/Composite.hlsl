#include "Common.hlsli"

ConstantBuffer<CompositeConstants> CompositeCB : register(b0);

[numthreads(16, 16, 1)]
void CSMain(ComputeShaderInput inInput)
{
    Texture2D color_texture = ResourceDescriptorHeap[CompositeCB.ColorSRV];
    RWTexture2D<float4> output= ResourceDescriptorHeap[CompositeCB.OutputUAV];
    
    float3 color = color_texture.Load(inInput.DispatchThreadID).rgb;
    
    color *= CompositeCB.Exposure;
    
    if (CompositeCB.Tonemapper == 1)
        color = ACESFilm(color);
    else if (CompositeCB.Tonemapper == 2)
        color = GT7Tonemap(color);
    
    if (CompositeCB.UseSRGB)
        color = LinearToSRGB(color);
    
    output[inInput.DispatchThreadID.xy] = float4(color, 1.0);
}
