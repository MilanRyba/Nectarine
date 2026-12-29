#include "Common.hlsli"
#include "CommonGetters.hlsli"
#include "FroxelCommon.hlsli"

struct PassConstants
{
    uint DepthBufferSRV;
    uint FroxelizerBufferSRV;
};
ConstantBuffer<PassConstants> cPass : register(b0);

[numthreads(8, 8, 1)]
void CSMain(ComputeShaderInput In)
{
    if (any(In.DispatchThreadID.xy >= cView.ViewDimensions))
        return;
    
    SetFroxelizerParams(cPass.FroxelizerBufferSRV);
    
    Texture2D<float> depth_buffer = ResourceDescriptorHeap[cPass.DepthBufferSRV];
    float depth = depth_buffer.Load(In.DispatchThreadID);
    
    int froxel_idx = GetFroxelIndex(In.DispatchThreadID.xy, LinearizeDepth(depth, cView.NearPlane, cView.FarPlane));
    
    RWByteAddressBuffer RWActiveFroxelFlags = ResourceDescriptorHeap[Froxelizer.ActiveFroxelFlagsUAV];
    RWActiveFroxelFlags.Store(froxel_idx, 1);
}
