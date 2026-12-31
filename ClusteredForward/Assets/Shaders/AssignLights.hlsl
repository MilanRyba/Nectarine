#include "Common.hlsli"
#include "CommonGetters.hlsli"
#include "FroxelCommon.hlsli"

#define THREAD_GROUP_SIZE 64
#define MAX_FROXEL_LIGHT_COUNT 256

struct PassConstants
{
    uint FroxelizerBufferSRV;
};
ConstantBuffer<PassConstants> cPass : register(b0);

// Group shared counter keeping track of how many lights intersect the current froxel
groupshared uint gsVisibleLightCount;
groupshared uint gsVisibleLightIndices[MAX_FROXEL_LIGHT_COUNT];

groupshared uint gsLightStartOffset;
groupshared uint gsWritableLightCount;

[numthreads(THREAD_GROUP_SIZE, 1, 1)]
void AssignLightsToFroxelsCS(ComputeShaderInput In)
{
    SetFroxelizerParams(cPass.FroxelizerBufferSRV);
    
#ifdef ACTIVE_FROXELS
    StructuredBuffer<uint> ActiveFroxelIndices = ResourceDescriptorHeap[Froxelizer.ActiveFroxelIndicesSRV];
    
    // One group corresponds to one active froxel
    uint active_froxel_idx = In.GroupID.x;
    
    // Retrieve the actual froxel index
    uint froxel_idx = ActiveFroxelIndices[active_froxel_idx];
    
    // Debug ========
    if (In.GroupIndex == 0)
    {
        RWByteAddressBuffer ProcessedFlags = ResourceDescriptorHeap[Froxelizer.ProcessedFroxelFlagsUAV];
        ProcessedFlags.Store(froxel_idx * 4, 1);
    }
    // Debug ========
#else
    uint froxel_idx = In.GroupID.x;
#endif
    
    StructuredBuffer<AABB> FroxelAABBs = ResourceDescriptorHeap[Froxelizer.FroxelAABBsSRV];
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
    
    RWByteAddressBuffer RWLightListIndexCounter = ResourceDescriptorHeap[Froxelizer.LightListIndexCounterUAV];
    RWStructuredBuffer<FroxelRecord> RWFroxelRecords = ResourceDescriptorHeap[Froxelizer.FroxelRecordsUAV];
    RWStructuredBuffer<uint> RWLightIndices = ResourceDescriptorHeap[Froxelizer.LightIndicesUAV];
    
    uint num_light_indices, stride;
    RWLightIndices.GetDimensions(num_light_indices, stride);
    
    if (In.GroupIndex == 0)
    {
        // RWLightListIndexCounter serves as a global counter where groups add their number of visible lights.
        // By reading the original value, a group gets the offset for writing their light indices into LightIndices buffer.
        RWLightListIndexCounter.InterlockedAdd(0, visible_light_count, gsLightStartOffset);

        // Calculate how many indices can actually be written.
        gsWritableLightCount = 0;
        if (gsLightStartOffset < num_light_indices)
        {
            gsWritableLightCount = min(visible_light_count, num_light_indices - gsLightStartOffset);
        }

        // Store a froxel record for the current froxel.
        // Froxel records are used during the shading pass to read the correct light indices of a froxel 
        // using a starting offset and the number of lights to read.
        FroxelRecord record;
        record.Offset = gsWritableLightCount > 0 ? gsLightStartOffset : 0;
        record.NumLights = gsWritableLightCount;
        RWFroxelRecords[froxel_idx] = record;
    }
    
    GroupMemoryBarrierWithGroupSync();
    
    // Store visible light indices into a global light index buffer
    for (uint j = In.GroupIndex; j < gsWritableLightCount; j += THREAD_GROUP_SIZE)
    {
        RWLightIndices[gsLightStartOffset + j] = gsVisibleLightIndices[j];
    }
}
