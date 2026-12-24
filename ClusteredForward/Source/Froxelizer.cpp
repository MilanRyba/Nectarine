#include "Nectarine/Pch.h"
#include "Froxelizer.h"

#include "GraphicsCommon.h"

#include "Nectarine/RHI/Device.h"
#include "Nectarine/RHI/Buffer.h"
#include "Nectarine/RHI/PipelineState.h"
#include "Nectarine/RHI/RootSignature.h"

#include "Nectarine/Core/Profiler.h"

void Froxelizer::Initialize(Device* inDevice, RootSignature* inCommonRootSignature)
{
	mDevice = inDevice;
	mCommonRootSignature = inCommonRootSignature;

	PipelineStateSettings settings = {};
	settings.SetRootSignature(mCommonRootSignature->GetRootSignature());
	settings.SetComputeShader("Assets/Shaders/Froxelization.hlsl", "FroxelizationCS");
	settings.SetName("PSO Froxelize Frustum");
	mPSOFroxelizeFrustum = new PipelineState(mDevice, settings);

	settings.SetComputeShader("Assets/Shaders/AssignLights.hlsl", "AssignLightsCS");
	settings.SetName("PSO Assign Lights To Froxels");
	mPSOAssignLights = new PipelineState(mDevice, settings);
}

void Froxelizer::FroxelizeFrustum(CommandContext& inContext, const FrameContext& inFrameContext, const RenderView& inView)
{
	NCR_PROFILE_GPU_SCOPE("Froxelize Frustum", inContext);

	const Uint3 FroxelGridDim = GetFroxelGridDimensions(inView);
	uint32_t num_froxels = FroxelGridDim.x * FroxelGridDim.y * FroxelGridDim.z;

	if (mFroxelAABBs == nullptr || mFroxelAABBs->GetNumElements() != num_froxels)
	{
		BufferSettings settings = BufferSettings::CreateStructured(num_froxels, sizeof(Vector4) * 2, EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
		mFroxelAABBs = mDevice->CreateBuffer(settings, "Froxel AABBs");
	}
	
	inContext.AddBarrier(mFroxelAABBs, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	
	inContext.SetPipelineState(mPSOFroxelizeFrustum->Get());
	inContext.SetComputeRootSignature(mCommonRootSignature);
	
	struct FroxelizeConstants
	{
		Uint3 FroxelGridDimensions;
		uint32_t FroxelAABBsUAV;
		Uint2 FroxelSize;
	} constants;
	constants.FroxelSize = Uint2(mFroxelScreenSize);
	constants.FroxelGridDimensions = FroxelGridDim;
	constants.FroxelAABBsUAV= mFroxelAABBs->GetUAV();
	inContext.SetRootCBV(ResourceBinding::PerInstance, constants);
	
	inView.BindViewConstants(inContext);
	inFrameContext.BindFrameConstants(inContext);

	inContext.Dispatch(Math::NumberOfThreadGroups(FroxelGridDim.x, 4, FroxelGridDim.y, 4, FroxelGridDim.z, 4));
}

void Froxelizer::AssignLightsToFroxels(CommandContext& inContext, const FrameContext& inFrameContext, const RenderView& inView)
{
	NCR_PROFILE_GPU_SCOPE("Assign Lights", inContext);

	const Uint3 FroxelGridDim = GetFroxelGridDimensions(inView);
	uint32_t num_froxels = FroxelGridDim.x * FroxelGridDim.y * FroxelGridDim.z;

	if (mLightIndexBuffer == nullptr || mFroxelLightCounts == nullptr || 
		mFroxelLightCounts->GetNumElements() != num_froxels)
	{
		BufferSettings settings = BufferSettings::CreateStructured(
			num_froxels * cMaxFroxelLightCount, sizeof(uint32_t), EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
		mLightIndexBuffer = mDevice->CreateBuffer(settings, "Light Index Buffer");

		settings = BufferSettings::CreateStructured(num_froxels, sizeof(uint32_t), EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
		mFroxelLightCounts = mDevice->CreateBuffer(settings, "Froxel Light Counts");
	}

	inContext.AddBarrier(mFroxelAABBs, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
	inContext.AddBarrier(mLightIndexBuffer, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	inContext.AddBarrier(mFroxelLightCounts, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

	inContext.SetPipelineState(mPSOAssignLights->Get());
	inContext.SetComputeRootSignature(mCommonRootSignature);

	struct
	{
		Uint3 FroxelGridDim;
		uint32_t FroxelAABBsSRV;
		uint32_t LightIndicesUAV;
		uint32_t FroxelLightCountsUAV;
	} params;
	params.FroxelGridDim = FroxelGridDim;
	params.FroxelAABBsSRV = mFroxelAABBs->GetSRV();
	params.LightIndicesUAV = mLightIndexBuffer->GetUAV();
	params.FroxelLightCountsUAV = mFroxelLightCounts->GetUAV();
	inContext.SetRootCBV(ResourceBinding::PerInstance, params);

	inView.BindViewConstants(inContext);
	inFrameContext.BindFrameConstants(inContext);

	inContext.Dispatch(FroxelGridDim.x, FroxelGridDim.y, FroxelGridDim.z);
}

Uint3 Froxelizer::GetFroxelGridDimensions(const RenderView& inView) const
{
	uint32_t froxel_gridX = Math::DivideAndRoundUp(inView.ViewportDimensions.x, mFroxelScreenSize);
	uint32_t froxel_gridY = Math::DivideAndRoundUp(inView.ViewportDimensions.y, mFroxelScreenSize);
	return Uint3(froxel_gridX, froxel_gridY, mNumFroxelsZ);
}
