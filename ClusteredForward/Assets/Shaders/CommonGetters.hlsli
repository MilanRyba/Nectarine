#ifndef __COMMON_GETTERS_HLSLI__
#define __COMMON_GETTERS_HLSLI__

#include "Bindless.hlsli"
#include "SharedWithShaders.h"

ConstantBuffer<ViewConstants> cView : register(b2);
ConstantBuffer<FrameConstants> cFrame : register(b3);

InstanceData GetInstance(uint inIdx)
{
    return cFrame.InstancesBuffer[inIdx];
}

MeshData GetMesh(uint inIdx)
{
    return cFrame.MeshesBuffer[inIdx];
}

MaterialData GetMaterial(uint inIdx)
{
    return cFrame.MaterialsBuffer[inIdx];
}

Light GetLight(uint inIdx)
{
    return cFrame.LightsBuffer[inIdx];
}

uint GetNumLights()
{
    return cFrame.NumLights;
}

#endif // __COMMON_GETTERS_HLSLI__
