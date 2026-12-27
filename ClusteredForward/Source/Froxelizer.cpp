#include "Nectarine/Pch.h"
#include "Froxelizer.h"

#include "GraphicsCommon.h"

#include "Nectarine/RHI/Device.h"
#include "Nectarine/RHI/Buffer.h"
#include "Nectarine/RHI/PipelineState.h"
#include "Nectarine/RHI/RootSignature.h"

#include "Nectarine/Core/Profiler.h"
#include "imgui.h"

void Froxelizer::Initialize(Device* inDevice, RootSignature* inCommonRootSignature, const RenderView* inView)
{
	mDevice = inDevice;
	mCommonRootSignature = inCommonRootSignature;
	mView = inView;

	PipelineStateSettings settings = {};
	settings.SetRootSignature(mCommonRootSignature->GetRootSignature());
	settings.SetComputeShader("Assets/Shaders/Froxelization.hlsl", "FroxelizationCS");
	settings.SetName("PSO Froxelize Frustum");
	mPSOFroxelizeFrustum = new PipelineState(mDevice, settings);

	settings.SetComputeShader("Assets/Shaders/AssignLights.hlsl", "AssignLightsCS");
	settings.SetName("PSO Assign Lights To Froxels");
	mPSOAssignLights = new PipelineState(mDevice, settings);

	Update();
}

void Froxelizer::Update()
{
	uint32_t froxel_gridX = Math::DivideAndRoundUp(mView->ViewportDimensions.x, mFroxelScreenSize);
	uint32_t froxel_gridY = Math::DivideAndRoundUp(mView->ViewportDimensions.y, mFroxelScreenSize);
	mFroxelGridDim = Uint3(froxel_gridX, froxel_gridY, mNumFroxelsZ);

	uint32_t num_froxels_prev = mNumFroxels;
	mNumFroxels = mFroxelGridDim.x * mFroxelGridDim.y * mFroxelGridDim.z;
	if (mNumFroxels == 0 || mNumFroxels == num_froxels_prev)
		return;

	BufferSettings settings;

	settings = BufferSettings::CreateStructured(mNumFroxels, sizeof(Vector4) * 2, EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
	mFroxelAABBs = mDevice->CreateBuffer(settings, "Froxel AABBs");

	settings = BufferSettings::CreateStructured(mNumFroxels * cAverageNumLightsPerFroxel, sizeof(uint32_t), EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
	mLightIndexBuffer = mDevice->CreateBuffer(settings, "Light Index Buffer");

	settings = BufferSettings::CreateStructured(mNumFroxels, sizeof(FroxelRecord), EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
	mFroxelRecords = mDevice->CreateBuffer(settings, "Froxel Records");

	settings = BufferSettings::CreateStructured(1, sizeof(uint32_t), EBufferFlags::UnorderedAccess);
	mLightListIndexCounter = mDevice->CreateBuffer(settings, "Light List Index Counter");
}

void Froxelizer::FroxelizeFrustum(CommandContext& inContext, const FrameContext& inFrameContext)
{
	NCR_PROFILE_GPU_SCOPE("Froxelize Frustum", inContext);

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
	constants.FroxelGridDimensions = mFroxelGridDim;
	constants.FroxelAABBsUAV= mFroxelAABBs->GetUAV();
	inContext.SetRootCBV(ResourceBinding::PerInstance, constants);
	
	mView->BindViewConstants(inContext);
	inFrameContext.BindFrameConstants(inContext);

	inContext.Dispatch(Math::NumberOfThreadGroups(mFroxelGridDim.x, 4, mFroxelGridDim.y, 4, mFroxelGridDim.z, 4));
}

void Froxelizer::AssignLightsToFroxels(CommandContext& inContext, const FrameContext& inFrameContext)
{
	NCR_PROFILE_GPU_SCOPE("Assign Lights", inContext);

	inContext.AddBarrier(mFroxelAABBs, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
	inContext.AddBarrier(mLightIndexBuffer, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	inContext.AddBarrier(mFroxelRecords, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	inContext.AddBarrier(mLightListIndexCounter, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

	inContext.SetPipelineState(mPSOAssignLights->Get());
	inContext.SetComputeRootSignature(mCommonRootSignature);

	inContext.ClearBufferUint(mLightListIndexCounter);

	struct
	{
		Uint3 FroxelGridDim;
		uint32_t FroxelAABBsSRV;
		uint32_t LightIndicesUAV;
		uint32_t FroxelRecordsUAV;
		uint32_t LightListIndexCounterUAV;
	} params;
	params.FroxelGridDim = mFroxelGridDim;
	params.FroxelAABBsSRV = mFroxelAABBs->GetSRV();
	params.LightIndicesUAV = mLightIndexBuffer->GetUAV();
	params.FroxelRecordsUAV = mFroxelRecords->GetUAV();
	params.LightListIndexCounterUAV = mLightListIndexCounter->GetUAV();
	inContext.SetRootCBV(ResourceBinding::PerInstance, params);

	mView->BindViewConstants(inContext);
	inFrameContext.BindFrameConstants(inContext);

	inContext.Dispatch(mFroxelGridDim.x, mFroxelGridDim.y, mFroxelGridDim.z);
}

void Froxelizer::DrawUI()
{
	if (ImGui::CollapsingHeader("Froxelizer"))
	{
		bool dirty = false;

		dirty |= ImGui::SliderInt("Froxel Screen Size", &mFroxelScreenSize, 8, 64);
		dirty |= ImGui::SliderInt("Num Froxels Z", &mNumFroxelsZ, 8, 64);

		if (dirty)
			Update();

		ImGui::Separator();
		ImGui::Text("Grid Dimensions: (%u, %u, %u)", mFroxelGridDim.x, mFroxelGridDim.y, mFroxelGridDim.z);
		ImGui::Text("Total Number Of Froxels: %u", mNumFroxels);
	}
}

Vector2 Froxelizer::GetFroxelGridParams() const
{
	const float Near = mView->Camera.GetNear();
	const float Far = mView->Camera.GetFar();

	Vector2 params;
	params.x = (float)mNumFroxelsZ / log(Far / Near);
	params.y = ((float)mNumFroxelsZ * log(Near)) / log(Far / Near);
	return params;
}
