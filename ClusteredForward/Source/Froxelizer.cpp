#include "Nectarine/Pch.h"
#include "Froxelizer.h"

#include "GraphicsCommon.h"

#include "Nectarine/RHI/Device.h"
#include "Nectarine/RHI/Buffer.h"
#include "Nectarine/RHI/PipelineState.h"
#include "Nectarine/RHI/RootSignature.h"

#include "Nectarine/Core/Profiler.h"

#include "NectarineRenderer.h"

void Froxelizer::Initialize(Device* inDevice, RootSignature* inCommonRootSignature)
{
	mDevice = inDevice;
	mCommonRootSignature = inCommonRootSignature;

	PipelineStateSettings settings = {};
	settings.SetRootSignature(mCommonRootSignature->GetRootSignature());
	settings.SetComputeShader("Assets/Shaders/FroxelizeFrustum.hlsl", "CSMain");
	settings.SetName("PSO Froxelize Frustum");
	mPSOFroxelizeFrustum = new PipelineState(mDevice, settings);
}

void Froxelizer::FroxelizeFrustum(CommandContext& inContext, const FrameContext& inFrameContext, const RenderView& inView)
{
	NCR_PROFILE_GPU_SCOPE("Froxelize Frustum", inContext);

	const uint32_t FroxelGridDimX = Math::DivideAndRoundUp(inView.ViewportDimensions.x, mFroxelScreenSize);
	const uint32_t FroxelGridDimY = Math::DivideAndRoundUp(inView.ViewportDimensions.y, mFroxelScreenSize);
	
	uint32_t num_froxels = FroxelGridDimX * FroxelGridDimY * mNumFroxelsZ;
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
	constants.FroxelGridDimensions = Uint3(FroxelGridDimX, FroxelGridDimY, mNumFroxelsZ);
	constants.FroxelAABBsUAV= mFroxelAABBs->GetUAV();
	inContext.SetRootCBV(ResourceBinding::PerInstance, constants);
	
	inView.BindViewConstants(inContext);
	inFrameContext.BindFrameConstants(inContext);

	inContext.Dispatch(Math::NumberOfThreadGroups(FroxelGridDimX, 4, FroxelGridDimY, 4, mNumFroxelsZ, 4));
}
