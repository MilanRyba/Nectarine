#ifndef __FROXEL_COMMON_HLSLI__
#define __FROXEL_COMMON_HLSLI__

#include "Common.hlsli"
#include "CommonGetters.hlsli"

struct FroxelizerParams
{
    uint3 GridDimensions;    // Dimensions of the froxel grid
    uint NumFroxels;         // Total number of froxels
    uint2 FroxelSize;        // Size in pixels of a froxel in screen space
    float2 GridParams;       // X = scale, Y = bias for calculating a froxel slice from depth
    
    // Buffer containing AABB's for each froxel as a result of froxelization.
    // (RW)StructuredBuffer<AABB>
    uint FroxelAABBsSRV;
    uint FroxelAABBsUAV;
    
    // Buffer with flags for each froxel determining if it is active this frame.
	// Only active froxels will be considered for light assignment.
    // (RW)ByteAddressBuffer
    uint ActiveFroxelFlagsSRV;
    uint ActiveFroxelFlagsUAV;
    
    // After DetectActiveFroxelsCS, ActiveFroxelFlags buffer contains information about 
    // which froxels in the scene are currentlu active.
    // This buffer serves as a compacted list housing 1D indices of these active froxels.
    // (RW)StructuredBuffer<uint>
    uint ActiveFroxelIndicesSRV;
    uint ActiveFroxelIndicesUAV;
    
    // Buffer holding the arguments for an indirect dispatch, populated in CompactActiveFroxelsCS.
    // We use indirect dispatch to launch as many thread groups as there are active froxels.
    // X = Number of active froxels, Y = Z = 1.
    // RWByteAddressBuffer
    uint DispatchArgsUAV;
    
    // Buffer for storing indices of visible lights. Each froxel builds it's own list and writes it here.
    // (RW)StructuredBuffer<uint>
    uint LightIndicesSRV;
    uint LightIndicesUAV;
    
    // Buffer of froxel records. Used during rendering to find light indices corresponding to a particular froxel.
    // (RW)StructuredBuffer<FroxelRecord>
    uint FroxelRecordsSRV;
    uint FroxelRecordsUAV;
    
    // Buffer with only a single uint serving as a counter.
    // Used during light assignment pass to determine the offset for writing light indices.
    // RWByteAddressBuffer
    uint LightListIndexCounterUAV;
    
    
    uint ProcessedFroxelFlagsSRV;
    uint ProcessedFroxelFlagsUAV;
};
static FroxelizerParams Froxelizer;

struct FroxelRecord
{
    uint Offset;
    uint NumLights;
};

// Sets the global Froxelizer struct. Call this at the start of your shader before working with Froxelizer.
void SetFroxelizerParams(uint inFroxelizerBufferSRV)
{
    StructuredBuffer<FroxelizerParams> froxelizer_buffer = ResourceDescriptorHeap[inFroxelizerBufferSRV];
    Froxelizer = froxelizer_buffer[0];
}

// Compute the staring depth of a froxel.
// Tiago Sousa & Jean Geffroy 2016, "The devil is in the details:  idTech 666"
// https://advances.realtimerendering.com/s2016/Siggraph2016_idTech6.pdf
float FroxelDepthFromSlice(uint inSlice)
{
    return cView.NearPlane * pow(cView.FarPlane / cView.NearPlane, (float)inSlice / Froxelizer.GridDimensions.z);
}

// Inverse of the above function. Get 1D froxel from screen space coordinates and a view space depth.
uint GetFroxelIndex(const float2 inScreenPos, float inViewDepth)
{
    uint3 froxel_coord;
    froxel_coord.xy = uint2(floor(inScreenPos / Froxelizer.FroxelSize));
    froxel_coord.z = (uint) floor(log(max(inViewDepth, cView.NearPlane)) * Froxelizer.GridParams.x - Froxelizer.GridParams.y);

    froxel_coord = min(froxel_coord, Froxelizer.GridDimensions - 1);
    return Flatten3D(froxel_coord, Froxelizer.GridDimensions.xy);
}

#endif // __FROXEL_COMMON_HLSLI__
