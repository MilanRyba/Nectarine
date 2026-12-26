#include "Common.hlsli"
#include "CommonGetters.hlsli"
#include "Bindless.hlsli"

// Each dispatched thread computes the bounds for one froxel

struct FroxelizeConstants
{
    uint3 FroxelGridDim; // Dimensions of the froxel grid
    uint FroxelAABBsUAV;
    uint2 FroxelSize; // Size of a froxel in screen space
};
ConstantBuffer<FroxelizeConstants> cFroxelize : register(b0);

// Compute the staring depth of a froxel.
// Tiago Sousa & Jean Geffroy 2016, "The devil is in the details:  idTech 666"
// https://advances.realtimerendering.com/s2016/Siggraph2016_idTech6.pdf
float FroxelDepthFromSlice(uint inSlice)
{
    return cView.NearPlane * pow(cView.FarPlane / cView.NearPlane, (float) inSlice / cFroxelize.FroxelGridDim.z);
}

float3 RayFromOriginIntersectZ(float3 inDirection, float inZ)
{
    const float3 Normal = float3(0, 0, 1);
    float t = inZ / dot(inDirection, Normal);
    return t * inDirection;
}

[numthreads(4, 4, 4)]
void FroxelizationCS(ComputeShaderInput In)
{
    if (any(In.DispatchThreadID >= cFroxelize.FroxelGridDim))
        return;
    
    // Bottom-left and top-right corners of the froxel in screen space
    float2 aabb_min_ss = In.DispatchThreadID.xy * cFroxelize.FroxelSize.xy;
    float2 aabb_max_ss = (In.DispatchThreadID.xy + 1) * cFroxelize.FroxelSize.xy;
    
    // Transfrom screen space points to view space on the near plane
    float3 aabb_min_vs = ScreenToView(float4(aabb_min_ss, 0.0, 1.0), cView.ViewDimensionsInv, cView.ClipToView).xyz;
    float3 aabb_max_vs = ScreenToView(float4(aabb_max_ss, 0.0, 1.0), cView.ViewDimensionsInv, cView.ClipToView).xyz;
    
    // Compute the near and far plane of the current froxel
    float near = FroxelDepthFromSlice(In.DispatchThreadID.z);
    float far = FroxelDepthFromSlice(In.DispatchThreadID.z + 1);
    
    // Find the min and max points on the near and far planes
    float3 min_near = RayFromOriginIntersectZ(aabb_min_vs, near);
    float3 min_far = RayFromOriginIntersectZ(aabb_min_vs, far);
    float3 max_near = RayFromOriginIntersectZ(aabb_max_vs, near);
    float3 max_far = RayFromOriginIntersectZ(aabb_max_vs, far);
    
    float3 aabb_min = min(min(min_near, max_near), min(min_far, max_far));
    float3 aabb_max = max(max(min_near, max_near), max(min_far, max_far));
    AABB aabb = { float4(aabb_min, 1.0), float4(aabb_max, 1.0) };
    
    RWStructuredBuffer<AABB> RWFroxelAABBs = ResourceDescriptorHeap[cFroxelize.FroxelAABBsUAV];
    uint froxel_idx = Flatten3D(In.DispatchThreadID, cFroxelize.FroxelGridDim.xy);
    RWFroxelAABBs[froxel_idx] = aabb;
}
