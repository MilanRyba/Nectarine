#include "Common.hlsli"
#include "CommonGetters.hlsli"
#include "Bindless.hlsli"
#include "FroxelCommon.hlsli"

#define THREAD_GROUP_SIZE 64

struct PassConstants
{
    uint FroxelizerBufferSRV;
};
ConstantBuffer<PassConstants> cPass : register(b0);

[numthreads(THREAD_GROUP_SIZE, 1, 1)]
void FroxelizationCS(ComputeShaderInput In)
{
    SetFroxelizerParams(cPass.FroxelizerBufferSRV);
    
    uint froxel_idx = In.DispatchThreadID.x;
    if (any(froxel_idx >= Froxelizer.NumFroxels))
        return;
    
    uint3 froxel_index3D = Unflatten3D(froxel_idx, Froxelizer.GridDimensions.xy);
    
    // Bottom-left and top-right corners of the froxel in screen space
    float2 aabb_min_ss = froxel_index3D.xy * Froxelizer.FroxelSize.xy;
    float2 aabb_max_ss = (froxel_index3D.xy + 1) * Froxelizer.FroxelSize.xy;
    
    // Transfrom screen space points to view space on the near plane
    float3 aabb_min_vs = ScreenToView(float4(aabb_min_ss, 0.0, 1.0), cView.ViewDimensionsInv, cView.ClipToView).xyz;
    float3 aabb_max_vs = ScreenToView(float4(aabb_max_ss, 0.0, 1.0), cView.ViewDimensionsInv, cView.ClipToView).xyz;
    
    // Compute the near and far plane of the current froxel
    float near = FroxelDepthFromSlice(froxel_index3D.z);
    float far = FroxelDepthFromSlice(froxel_index3D.z + 1);
    
    // Find the min and max points on the near and far planes
    float3 min_near = RayFromOriginIntersectZ(aabb_min_vs, near);
    float3 min_far = RayFromOriginIntersectZ(aabb_min_vs, far);
    float3 max_near = RayFromOriginIntersectZ(aabb_max_vs, near);
    float3 max_far = RayFromOriginIntersectZ(aabb_max_vs, far);
    
    float3 aabb_min = min(min(min_near, max_near), min(min_far, max_far));
    float3 aabb_max = max(max(min_near, max_near), max(min_far, max_far));
    AABB aabb = { float4(aabb_min, 1.0), float4(aabb_max, 1.0) };
    
    RWStructuredBuffer<AABB> RWFroxelAABBs = ResourceDescriptorHeap[Froxelizer.FroxelAABBsUAV];
    RWFroxelAABBs[froxel_idx] = aabb;
}
