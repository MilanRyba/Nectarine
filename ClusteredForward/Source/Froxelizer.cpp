#include "Nectarine/Pch.h"
#include "Froxelizer.h"

#include "GraphicsCommon.h"

#include "Nectarine/RHI/Device.h"
#include "Nectarine/RHI/Buffer.h"
#include "Nectarine/RHI/PipelineState.h"
#include "Nectarine/RHI/RootSignature.h"

#include "Nectarine/Core/Profiler.h"
#include "Nectarine/Graphics/ImGuiHelper.h"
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

	settings.SetComputeShader("Assets/Shaders/ActiveFroxelDetection.hlsl", "CSMain");
	settings.SetName("PSO Detect Active Froxels");
	mPSODetectActiveFroxels = new PipelineState(mDevice, settings);

	settings.SetComputeShader("Assets/Shaders/AssignLights.hlsl", "AssignLightsCS");
	settings.SetName("PSO Assign Lights To Froxels");
	mPSOAssignLights = new PipelineState(mDevice, settings);

	UpdateResources();
}

void Froxelizer::UpdateResources()
{
	uint32_t froxel_gridX = Math::DivideAndRoundUp(mView->ViewportDimensions.x, mFroxelScreenSize);
	uint32_t froxel_gridY = Math::DivideAndRoundUp(mView->ViewportDimensions.y, mFroxelScreenSize);
	mParams.GridDimensions = Uint3(froxel_gridX, froxel_gridY, mNumFroxelsZ);

	uint32_t num_froxels_prev = mStats.TotalNumFroxels;
	mStats.TotalNumFroxels = mParams.GridDimensions.x * mParams.GridDimensions.y * mParams.GridDimensions.z;
	if (mStats.TotalNumFroxels == 0 || mStats.TotalNumFroxels == num_froxels_prev)
		return;

	BufferSettings settings;

	settings = BufferSettings::CreateStructured(mStats.TotalNumFroxels, sizeof(Vector4) * 2, EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
	mFroxelAABBs = mDevice->CreateBuffer(settings, "Froxel AABBs");

	settings = BufferSettings::CreateRaw(mStats.TotalNumFroxels * sizeof(uint32_t), EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
	mActiveFroxelFlags = mDevice->CreateBuffer(settings, "Active Froxel Flags");

	settings = BufferSettings::CreateStructured(mStats.TotalNumFroxels * cAverageNumLightsPerFroxel, sizeof(uint32_t), EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
	mLightIndexBuffer = mDevice->CreateBuffer(settings, "Light Index Buffer");

	mStats.TotalLightIndices = mLightIndexBuffer->GetNumElements();

	settings = BufferSettings::CreateStructured(mStats.TotalNumFroxels, sizeof(FroxelRecord), EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
	mFroxelRecords = mDevice->CreateBuffer(settings, "Froxel Records");

	settings = BufferSettings::CreateRaw(sizeof(uint32_t), EBufferFlags::UnorderedAccess);
	mLightListIndexCounter = mDevice->CreateBuffer(settings, "Light List Index Counter");

	settings = BufferSettings::CreateReadback(mFroxelRecords->GetSize());
	mReadbackSlots[0].ReadbackBuffer = mDevice->CreateBuffer(settings, "Froxel Readback 0");
	mReadbackSlots[1].ReadbackBuffer = mDevice->CreateBuffer(settings, "Froxel Readback 1");

	mParams.FroxelSize = mFroxelScreenSize;
	mParams.GridParams = GetFroxelGridParams();
	mParams.FroxelAABBsSRV = mFroxelAABBs->GetSRV();
	mParams.FroxelAABBsUAV = mFroxelAABBs->GetUAV();
	mParams.ActiveFroxelFlagsSRV = mActiveFroxelFlags->GetSRV();
	mParams.ActiveFroxelFlagsUAV = mActiveFroxelFlags->GetUAV();
	mParams.LightIndicesSRV = mLightIndexBuffer->GetSRV();
	mParams.LightIndicesUAV = mLightIndexBuffer->GetUAV();
	mParams.FroxelRecordsSRV = mFroxelRecords->GetSRV();
	mParams.FroxelRecordsUAV = mFroxelRecords->GetUAV();
	mParams.LightListIndexCounterUAV = mLightListIndexCounter->GetUAV();

	settings = BufferSettings::CreateStructured(1, sizeof(FroxelizerParams));
	mFroxelizerBuffer = mDevice->CreateBuffer(settings, "Froxelizer Buffer", &mParams);
}

void Froxelizer::FroxelizeFrustum(CommandContext& inContext, const FrameContext& inFrameContext) const
{
	NCR_PROFILE_GPU_SCOPE("Froxelize Frustum", inContext);

	inContext.AddBarrier(mFroxelAABBs, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
	
	inContext.SetPipelineState(mPSOFroxelizeFrustum->Get());
	inContext.SetComputeRootSignature(mCommonRootSignature);

	inContext.SetRootCBV(ResourceBinding::PerInstance, mFroxelizerBuffer->GetSRV());
	
	mView->BindViewConstants(inContext);
	inFrameContext.BindFrameConstants(inContext);

	const Uint3 ThreadGroupSize = Uint3(4, 4, 4);
	inContext.Dispatch(Math::NumberOfThreadGroups(mParams.GridDimensions, ThreadGroupSize));
}

void Froxelizer::CullLights(CommandContext& inContext, const FrameContext& inFrameContext, Texture* inDepthBuffer) const
{
	if (inDepthBuffer == nullptr)
	{
		AssignLightsToFroxels(inContext, inFrameContext);
	}
	else
	{
		DetectActiveFroxels(inContext, inFrameContext, inDepthBuffer);
		
		// 2. Find unique froxels
		// 3. Build indirect dispatch args buffer
		// 4. AssignLightsToFroxels via ExecuteIndirect
		AssignLightsToFroxels(inContext, inFrameContext);
	}
}

uint32_t Froxelizer::PrepareForShading(CommandContext& inContext) const
{
	inContext.AddBarrier(mLightIndexBuffer, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	inContext.AddBarrier(mFroxelRecords, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

	return mFroxelizerBuffer->GetSRV();
}

void Froxelizer::StashReadbackSync(const SyncPoint& inSyncPoint)
{
	mReadbackSlots[mCurrentSlot % cFrameLatency].Sync = inSyncPoint;
	mCurrentSlot++;
}

void Froxelizer::DrawUI()
{
	GatherStatistics();

	if (ImGui::CollapsingHeader("Froxelizer", ImGuiTreeNodeFlags_DefaultOpen))
	{
		ImGui::Indent();

		bool dirty = false;

		dirty |= ImGui::SliderInt("Froxel Screen Size", &mFroxelScreenSize, 8, 64);
		dirty |= ImGui::SliderInt("Num Froxels Z", &mNumFroxelsZ, 8, 64);

		if (dirty)
			UpdateResources();

		ImGui::Checkbox("Gather Statistics", &mReadbackFroxelRecords);
		ImGui::SameLine();
		ImGuiHelper::HelpMarker(
			"Enabling this setting reads back data from the GPU to calculate statistics about the light assignment pass.");

		ImGui::SeparatorText("Statistics");
		ImGui::Spacing();

		// Buffer utilizations
		float bufferUtilization = mStats.TotalLightIndices > 0
			? 100.0f * static_cast<float>(mStats.TotalLightIndicesUsed) / static_cast<float>(mStats.TotalLightIndices) : 0.0f;

		float emptyFroxelPercentage = mStats.TotalNumFroxels > 0
			? 100.0f * static_cast<float>(mStats.EmptyFroxels) / static_cast<float>(mStats.TotalNumFroxels) : 0.0f;

		// Light index buffer statistics
		ImGui::SeparatorText("Light Index Buffer");

		ImGui::Text("Used/Total: %u/%u", mStats.TotalLightIndicesUsed, mStats.TotalLightIndices);
		ImGui::ProgressBar(bufferUtilization / 100.0f, ImVec2(-1.0f, 0.0f), nullptr);

		ImGui::Spacing();

		// Froxel statistics
		ImGui::SeparatorText("Froxel Statistics");

		ImGui::Text("Grid Dimensions: (%u, %u, %u)", mParams.GridDimensions.x, mParams.GridDimensions.y, mParams.GridDimensions.z);
		ImGui::Text("Total Froxels: %u", mStats.TotalNumFroxels);
		ImGui::Text("Average Lights per Froxel: %.2f", mStats.AverageLightsPerFroxel);
		ImGui::Text("Maximum Lights in a Froxel: %u", mStats.MaxLightsInFroxel);
		ImGui::Text("Empty Froxels: %u (%.1f%%)", mStats.EmptyFroxels, emptyFroxelPercentage);

		ImGui::PlotHistogram("Lights per froxel", mStats.Histogram.data(), (int)mStats.Histogram.size(), 0, nullptr, 0.0f, FLT_MAX, ImVec2(0, 125));

		ImGui::SliderInt("Histogram Bins", &mNumHistogramBins, 32, 256);

		ImGui::Unindent();
	}
}

void Froxelizer::DetectActiveFroxels(CommandContext& inContext, const FrameContext& inFrameContext, Texture* inDepthBuffer) const
{
	NCR_PROFILE_GPU_SCOPE("Detect Active Froxels", inContext);

	inContext.AddBarrier(inDepthBuffer, D3D12_RESOURCE_STATE_DEPTH_READ);
	inContext.AddBarrier(mActiveFroxelFlags, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

	inContext.ClearBufferUint(mActiveFroxelFlags);

	inContext.SetPipelineState(mPSODetectActiveFroxels->Get());
	inContext.SetComputeRootSignature(mCommonRootSignature);

	struct
	{
		uint32_t DepthBufferSRV;
		uint32_t FroxelizerBufferSRV;
	} params;
	params.DepthBufferSRV = inDepthBuffer->GetSRV();
	params.FroxelizerBufferSRV = mFroxelizerBuffer->GetSRV();
	inContext.SetRootCBV(ResourceBinding::PerInstance, params);

	mView->BindViewConstants(inContext);
	inFrameContext.BindFrameConstants(inContext);

	const Uint3 NumThreads = Uint3(inDepthBuffer->GetWidth(), inDepthBuffer->GetHeight(), 1);
	const Uint3 ThreadGroupSize = Uint3(8, 8, 1);
	inContext.Dispatch(Math::NumberOfThreadGroups(NumThreads, ThreadGroupSize));
}

void Froxelizer::AssignLightsToFroxels(CommandContext& inContext, const FrameContext& inFrameContext) const
{
	{
		NCR_PROFILE_GPU_SCOPE("Assign Lights", inContext);

		inContext.AddBarrier(mFroxelAABBs, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
		inContext.AddBarrier(mLightIndexBuffer, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		inContext.AddBarrier(mFroxelRecords, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		inContext.AddBarrier(mLightListIndexCounter, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

		inContext.SetPipelineState(mPSOAssignLights->Get());
		inContext.SetComputeRootSignature(mCommonRootSignature);

		inContext.ClearBufferUint(mLightListIndexCounter);

		inContext.SetRootCBV(ResourceBinding::PerInstance, mFroxelizerBuffer->GetSRV());
		mView->BindViewConstants(inContext);
		inFrameContext.BindFrameConstants(inContext);

		inContext.Dispatch(mParams.GridDimensions);
	}

	// Readback froxel records for debugging
	{
		NCR_PROFILE_GPU_SCOPE("Readback Froxel Records", inContext);

		inContext.AddBarrier(mFroxelRecords, D3D12_RESOURCE_STATE_COPY_SOURCE);
		const Buffer* readback = mReadbackSlots[mCurrentSlot % cFrameLatency].ReadbackBuffer;
		uint64_t size = readback->GetSize();
		inContext.CopyBuffer(readback, 0, mFroxelRecords, 0, size);
	}
}

void Froxelizer::GatherStatistics()
{
	while (mSlotToReadback < mCurrentSlot)
	{
		FroxelReadbackSlot& readback = mReadbackSlots[mSlotToReadback % cFrameLatency];
		if (!readback.Sync.IsComplete())
			break;

		const FroxelRecord* data = (const FroxelRecord*)readback.ReadbackBuffer->GetMappedData();

		std::array<uint32_t, cMaxLightsPerFroxel + 1> histogram{};

		mStats.TotalLightIndicesUsed = 0;
		mStats.MaxLightsInFroxel = 0;
		mStats.EmptyFroxels = 0;

		for (uint32_t i = 0; i < mStats.TotalNumFroxels; i++)
		{
			const FroxelRecord& record = data[i];
			const uint32_t lightCount = record.NumLights;

			// Protect against unexpected values.
			if (lightCount > cMaxLightsPerFroxel)
				continue;

			histogram[lightCount]++;

			mStats.TotalLightIndicesUsed += lightCount;
			mStats.MaxLightsInFroxel = Math::Max(mStats.MaxLightsInFroxel, lightCount);
			mStats.EmptyFroxels += lightCount == 0 ? 1 : 0;
		}
		mStats.AverageLightsPerFroxel = (float)mStats.TotalLightIndicesUsed / (mStats.TotalNumFroxels);

		mStats.Histogram.resize(mNumHistogramBins + 1);
		for (uint32_t i = 0; i < mStats.Histogram.size(); ++i)
		{
			mStats.Histogram[i] = static_cast<float>(histogram[i]);
		}

		mSlotToReadback++;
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
