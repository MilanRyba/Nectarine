#ifndef __COMMON_GETTERS_HLSLI__
#define __COMMON_GETTERS_HLSLI__

#include "Bindless.hlsli"
#include "SharedWithShaders.h"

StructuredBuffer<ViewConstants> gViewBuffer : register(t2);
static const ViewConstants gViewConstants = gViewBuffer[0];

InstanceData GetInstance(uint inIdx)
{
    return gViewConstants.InstancesBuffer[inIdx];
}

MeshData GetMesh(uint inIdx)
{
    return gViewConstants.MeshesBuffer[inIdx];
}

MaterialData GetMaterial(uint inIdx)
{
    return gViewConstants.MaterialsBuffer[inIdx];
}

Light GetLight(uint inIdx)
{
    return gViewConstants.LightsBuffer[inIdx];
}

uint GetNumLights()
{
    return gViewConstants.NumLights;
}

#endif // __COMMON_GETTERS_HLSLI__
