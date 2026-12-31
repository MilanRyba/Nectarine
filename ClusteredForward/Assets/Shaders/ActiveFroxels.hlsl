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
void DetectActiveFroxelsCS(ComputeShaderInput In)
{
    if (any(In.DispatchThreadID.xy >= (uint2)cView.ViewDimensions))
        return;
    
    SetFroxelizerParams(cPass.FroxelizerBufferSRV);
    
    Texture2D<float> DepthBuffer = ResourceDescriptorHeap[cPass.DepthBufferSRV];
    float depth = DepthBuffer.Load(In.DispatchThreadID);
    
    // Ignore pixels where the depth prepass didn't render geometry
    if (depth >= 1.0f)
        return;
    
    int froxel_idx = GetFroxelIndex(In.DispatchThreadID.xy, LinearizeDepth(depth, cView.NearPlane, cView.FarPlane));
    
    RWByteAddressBuffer RWActiveFroxelFlags = ResourceDescriptorHeap[Froxelizer.ActiveFroxelFlagsUAV];
    
    uint byte_offset = froxel_idx * sizeof(uint);
    // RWActiveFroxelFlags.Store(byte_offset, 1);
    
    // This slows the shader considerably, so we use the above
    uint unused;
    RWActiveFroxelFlags.InterlockedOr(byte_offset, 1, unused);
}

#define THREAD_GROUP_SIZE 256

[numthreads(THREAD_GROUP_SIZE, 1, 1)]
void CompactActiveFroxelsCS(ComputeShaderInput In)
{
    SetFroxelizerParams(cPass.FroxelizerBufferSRV);
    
    uint froxel_idx = In.DispatchThreadID.x;
    
    ByteAddressBuffer ActiveFroxelFlags = ResourceDescriptorHeap[Froxelizer.ActiveFroxelFlagsSRV];
    RWStructuredBuffer<uint> RWActiveFroxelIndices = ResourceDescriptorHeap[Froxelizer.ActiveFroxelIndicesUAV];
    RWByteAddressBuffer RWDispatchArgs = ResourceDescriptorHeap[Froxelizer.DispatchArgsUAV];

    // Thread zero initializes Y and Z
    if (froxel_idx == 0)
    {
        RWDispatchArgs.Store(4, 1);
        RWDispatchArgs.Store(8, 1);
    }
    
    // Ignore threads outside the froxel grid
    if (froxel_idx >= Froxelizer.NumFroxels)
        return;
    
    // Ignore inactive froxels
    // TODO: Could the problem be that every thread fails this condition
    // and no one writes anything into the dispatch args buffer.
    // Thus no light assignment shader would be launched.
    uint byte_offset = froxel_idx * sizeof(uint);
    if (ActiveFroxelFlags.Load(byte_offset) == 0)
        return;
    
    // Reserve a position in the compacted list
    uint slot;
    RWDispatchArgs.InterlockedAdd(0, 1, slot);
    
    RWActiveFroxelIndices[slot] = froxel_idx;
}
