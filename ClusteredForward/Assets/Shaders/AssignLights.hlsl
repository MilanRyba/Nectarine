#include "Common.hlsli"
#include "CommonGetters.hlsli"

#define THREAD_GROUP_SIZE 64
#define MAX_FROXEL_LIGHT_COUNT 512

struct PassConstants
{
    uint3 FroxelGridDim; // Dimensions of the froxel grid
    uint FroxelAABBsSRV;
    uint LightIndicesUAV;
    uint FroxelRecordsUAV;
    uint LightListIndexCounterUAV;
};
ConstantBuffer<PassConstants> cPass : register(b0);

struct FroxelRecord
{
    uint Offset;
    uint NumLights;
};

// Counter keeping track of how many lights intersect the cluster.
groupshared uint gsVisibleLightCount;
groupshared uint gsVisibleLightIndices[MAX_FROXEL_LIGHT_COUNT];

groupshared uint gsLightStartOffset;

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
    
    // Find all visible point lights and add their indices into a groupshared light index list
    for (uint i = In.GroupIndex; i < cFrame.NumLights; i += THREAD_GROUP_SIZE)
    {
        // Load the world-space light
        Light light = GetLight(i);
            
        // Transform its position into view space
        float3 positionVS = mul(cView.WorldToView, float4(light.Position, 1.0f)).xyz;

        if (SphereAABBIntersection(positionVS, light.Range, froxel_aabb.Min.xyz, froxel_aabb.Max.xyz))
        {
            // Reserve a slot in the shared light index array
            uint slot;

            InterlockedAdd(gsVisibleLightCount, 1, slot);

            // Avoid writing outside the allocated array
            if (slot < MAX_FROXEL_LIGHT_COUNT)
                gsVisibleLightIndices[slot] = i;
        }
    }

    // Make sure all threads have finished writing to shared memory
    GroupMemoryBarrierWithGroupSync();
    
    // Clamp the number of visible lights in case of overflow
    uint visible_light_count = min(gsVisibleLightCount, MAX_FROXEL_LIGHT_COUNT);
    
    RWStructuredBuffer<uint> LightListIndexCounter = ResourceDescriptorHeap[cPass.LightListIndexCounterUAV];
    RWStructuredBuffer<FroxelRecord> FroxelRecords = ResourceDescriptorHeap[cPass.FroxelRecordsUAV];
    RWStructuredBuffer<uint> LightIndices = ResourceDescriptorHeap[cPass.LightIndicesUAV];
    
    if (In.GroupIndex == 0)
    {
        // LightListIndexCounter serves as a global counter where groups add their number of visible lights.
        // By reading the original value, a group gets the offset for writing their light indices into LightIndices buffer.
        InterlockedAdd(LightListIndexCounter[0], visible_light_count, gsLightStartOffset);

        // Store a froxel record for the current froxel.
        // Froxel records are used during the shading pass to read the correct light indices of a froxel 
        // using a starting offset and the number of lights to read.
        FroxelRecord record;
        record.Offset = gsLightStartOffset;
        record.NumLights = visible_light_count;
        FroxelRecords[froxel_idx] = record;
    }
    
    GroupMemoryBarrierWithGroupSync();
    
    // Store visible light indices into a global light index buffer
    for (uint j = In.GroupIndex; j < visible_light_count; j += THREAD_GROUP_SIZE)
    {
        LightIndices[gsLightStartOffset + j] = gsVisibleLightIndices[j];
    }
}
