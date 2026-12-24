#include "Common.hlsli"
#include "CommonGetters.hlsli"

#define THREAD_GROUP_SIZE 64
#define MAX_FROXEL_LIGHT_COUNT 64

struct PassConstants
{
    uint3 FroxelGridDim; // Dimensions of the froxel grid
    uint FroxelAABBsSRV;
    uint LightIndicesUAV;
    uint FroxelLightCountsUAV;
};
ConstantBuffer<PassConstants> cPass : register(b0);

// Counter keeping track of how many lights intersect the cluster.
groupshared uint gsVisibleLightCount;
groupshared uint gsVisibleLightIndices[MAX_FROXEL_LIGHT_COUNT];

[numthreads(THREAD_GROUP_SIZE, 1, 1)]
void AssignLightsCS(ComputeShaderInput In)
{
    uint froxel_idx = Flatten3D(In.GroupID, cPass.FroxelGridDim.xy);
    
    StructuredBuffer<AABB> FroxelAABBs = ResourceDescriptorHeap[cPass.FroxelAABBsSRV];
    AABB froxel_aabb = FroxelAABBs[froxel_idx];
    
    // Initialize shared memory by the first thread in a group
    if (In.GroupIndex == 0)
    {
        gsVisibleLightCount = 0;
    }
    
    GroupMemoryBarrierWithGroupSync();
    
    for (uint i = In.GroupIndex; i < cFrame.NumLights; i += THREAD_GROUP_SIZE)
    {
        if (i < cFrame.NumLights)
        {
            // Load the world-space light
            Light light = GetLight(i);
            
            // TODO: Get rid of this if statement
            if (light.IsPoint)
            {
                // Transform its position into view space
                float3 positionVS = mul(cView.WorldToView, float4(light.Position, 1.0f)).xyz;

                if (SphereAABBIntersection(positionVS, light.Range, froxel_aabb.Min.xyz, froxel_aabb.Max.xyz))
                {
                    // Reserve a slot in the shared light index array
                    uint slot;

                    InterlockedAdd(gsVisibleLightCount, 1, slot);

                    // Avoid writing outside the allocated array.
                    if (slot < MAX_FROXEL_LIGHT_COUNT)
                        gsVisibleLightIndices[slot] = i;
                }
            }
        }
    }

    // Make sure all threads have finished writing to shared memory
    GroupMemoryBarrierWithGroupSync();
    
    // Clamp the number of visible lights in case of overflow
    uint visible_count = min(gsVisibleLightCount, MAX_FROXEL_LIGHT_COUNT);
    
    RWStructuredBuffer<uint> LightIndices = ResourceDescriptorHeap[cPass.LightIndicesUAV];
    RWStructuredBuffer<uint> FroxelLightCounts = ResourceDescriptorHeap[cPass.FroxelLightCountsUAV];
    
    uint cluster_offset = froxel_idx * MAX_FROXEL_LIGHT_COUNT;
    
    // Store visible light indices into a global light index buffer
    for (uint i = In.GroupIndex; i < visible_count; i += THREAD_GROUP_SIZE)
    {
        LightIndices[cluster_offset + i] = gsVisibleLightIndices[i];
    }

    // Store the number of lights assigned to this cluster
    if (In.GroupIndex == 0)
    {
        FroxelLightCounts[froxel_idx] = visible_count;
    }
}