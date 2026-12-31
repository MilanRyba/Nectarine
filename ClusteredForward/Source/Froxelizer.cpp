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

	settings.SetComputeShader("Assets/Shaders/ActiveFroxels.hlsl", "DetectActiveFroxelsCS");
	settings.SetName("PSO Detect Active Froxels");
	mPSODetectActiveFroxels = new PipelineState(mDevice, settings);

	settings.SetComputeShader("Assets/Shaders/ActiveFroxels.hlsl", "CompactActiveFroxelsCS");
	settings.SetName("PSO Compact Active Froxels");
	mPSOCompactActiveFroxels = new PipelineState(mDevice, settings);

	settings.SetComputeShader("Assets/Shaders/AssignLights.hlsl", "AssignLightsToFroxelsCS");
	settings.SetName("PSO Assign Lights To Froxels");
	mPSOAssignLights = new PipelineState(mDevice, settings);

	settings.SetComputeShader("Assets/Shaders/AssignLights.hlsl", "AssignLightsToFroxelsCS", { "ACTIVE_FROXELS" });
	settings.SetName("PSO Assign Lights To Froxels (Active)");
	mPSOAssignLightsActive = new PipelineState(mDevice, settings);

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

	// Buffers created as raw (byte address buffers) are later cleared with ClearUnorderedAccessViewUint.
	// This operation only supports raw and typed UAV views, but not structured buffer UAV views.

	settings = BufferSettings::CreateStructured(mStats.TotalNumFroxels, sizeof(Vector4) * 2, 
		EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
	mFroxelAABBs = mDevice->CreateBuffer(settings, "Froxel AABBs");

	settings = BufferSettings::CreateRaw(mStats.TotalNumFroxels * sizeof(uint32_t), 
		EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
	mActiveFroxelFlags = mDevice->CreateBuffer(settings, "Active Froxel Flags");

	settings = BufferSettings::CreateStructured(mStats.TotalNumFroxels, sizeof(uint32_t), 
		EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
	mActiveFroxelIndices = mDevice->CreateBuffer(settings, "Active Froxel Indices");

	settings = BufferSettings::CreateRaw(sizeof(D3D12_DISPATCH_ARGUMENTS), EBufferFlags::UnorderedAccess);
	mDispatchArguments = mDevice->CreateBuffer(settings, "Active Froxel Dispatch Args");

	settings = BufferSettings::CreateStructured(mStats.TotalNumFroxels * cAverageNumLightsPerFroxel, sizeof(uint32_t), 
		EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
	mLightIndices = mDevice->CreateBuffer(settings, "Light Index Buffer");

	mStats.TotalLightIndices = mLightIndices->GetNumElements();

	settings = BufferSettings::CreateStructured(mStats.TotalNumFroxels, sizeof(FroxelRecord), 
		EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
	mFroxelRecords = mDevice->CreateBuffer(settings, "Froxel Records");

	settings = BufferSettings::CreateRaw(sizeof(uint32_t), EBufferFlags::UnorderedAccess);
	mLightListIndexCounter = mDevice->CreateBuffer(settings, "Light List Index Counter");

	settings = BufferSettings::CreateReadback(mFroxelRecords->GetSize() + sizeof(Uint3));
	mReadbackSlots[0].ReadbackBuffer = mDevice->CreateBuffer(settings, "Froxel Readback 0");
	mReadbackSlots[1].ReadbackBuffer = mDevice->CreateBuffer(settings, "Froxel Readback 1");


	settings = BufferSettings::CreateRaw(mStats.TotalNumFroxels * sizeof(uint32_t),
		EBufferFlags::ShaderResource | EBufferFlags::UnorderedAccess);
	mProcessedFroxelFlags = mDevice->CreateBuffer(settings, "Processed Flags");

	mParams.NumFroxels = mStats.TotalNumFroxels;
	mParams.FroxelSize = mFroxelScreenSize;
	mParams.GridParams = GetFroxelGridParams();
	mParams.FroxelAABBsSRV = mFroxelAABBs->GetSRV();
	mParams.FroxelAABBsUAV = mFroxelAABBs->GetUAV();
	mParams.ActiveFroxelFlagsSRV = mActiveFroxelFlags->GetSRV();
	mParams.ActiveFroxelFlagsUAV = mActiveFroxelFlags->GetUAV();
	mParams.ActiveFroxelIndicesSRV = mActiveFroxelIndices->GetSRV();
	mParams.ActiveFroxelIndicesUAV = mActiveFroxelIndices->GetUAV();
	mParams.DispatchArgsUAV = mDispatchArguments->GetUAV();
	mParams.LightIndicesSRV = mLightIndices->GetSRV();
	mParams.LightIndicesUAV = mLightIndices->GetUAV();
	mParams.FroxelRecordsSRV = mFroxelRecords->GetSRV();
	mParams.FroxelRecordsUAV = mFroxelRecords->GetUAV();
	mParams.LightListIndexCounterUAV = mLightListIndexCounter->GetUAV();

	mParams.ProcessedFroxelFlagsSRV = mProcessedFroxelFlags->GetSRV();
	mParams.ProcessedFroxelFlagsUAV = mProcessedFroxelFlags->GetUAV();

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

	const Uint3 NumThreads = Uint3(mStats.TotalNumFroxels, 1, 1);
	const Uint3 ThreadGroupSize = Uint3(64, 1, 1);
	inContext.Dispatch(Math::NumberOfThreadGroups(NumThreads, ThreadGroupSize));
}

void Froxelizer::CullLights(CommandContext& inContext, const FrameContext& inFrameContext, Texture* inDepthBuffer) const
{
	bool active_froxels = inDepthBuffer != nullptr;

	if (active_froxels)
	{
		DetermineActiveFroxels(inContext, inFrameContext, inDepthBuffer);
	}

	AssignLightsToFroxels(inContext, inFrameContext, active_froxels);
}

uint32_t Froxelizer::PrepareForShading(CommandContext& inContext) const
{
	inContext.AddBarrier(mLightIndices, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	inContext.AddBarrier(mFroxelRecords, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

	inContext.AddBarrier(mActiveFroxelFlags, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
	inContext.AddBarrier(mProcessedFroxelFlags, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);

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

		ImGui::Text("Dispatch Args: (X: %u, Y: %u, Z: %u)", mStats.DispatchArgs.x, mStats.DispatchArgs.y, mStats.DispatchArgs.z);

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

void Froxelizer::DetermineActiveFroxels(CommandContext& inContext, const FrameContext& inFrameContext, Texture* inDepthBuffer) const
{
	struct
	{
		uint32_t DepthBufferSRV;
		uint32_t FroxelizerBufferSRV;
	} params;
	params.DepthBufferSRV = inDepthBuffer->GetSRV();
	params.FroxelizerBufferSRV = mFroxelizerBuffer->GetSRV();

	{
		NCR_PROFILE_GPU_SCOPE("Detect Active Froxels", inContext);

		// TODO: Is the DEPTH_READ state flag needed?
		inContext.AddBarrier(inDepthBuffer, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
		inContext.AddBarrier(mActiveFroxelFlags, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

		// Clear the buffer to set all froxels as inactive. The shader only marks the active ones.
		inContext.ClearBufferUint(mActiveFroxelFlags);
		inContext.AddUAVBarrier(mActiveFroxelFlags);

		inContext.SetPipelineState(mPSODetectActiveFroxels->Get());
		inContext.SetComputeRootSignature(mCommonRootSignature);

		inContext.SetRootCBV(ResourceBinding::PerInstance, params);

		mView->BindViewConstants(inContext);
		inFrameContext.BindFrameConstants(inContext);

		const Uint3 NumThreads = Uint3(inDepthBuffer->GetWidth(), inDepthBuffer->GetHeight(), 1);
		const Uint3 ThreadGroupSize = Uint3(8, 8, 1);
		inContext.Dispatch(Math::NumberOfThreadGroups(NumThreads, ThreadGroupSize));
	}

	{
		NCR_PROFILE_GPU_SCOPE("Compact Active Froxels", inContext);

		inContext.AddBarrier(mActiveFroxelFlags, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
		inContext.AddBarrier(mActiveFroxelIndices, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		inContext.AddBarrier(mDispatchArguments, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

		// Reset dispatch arguments to zero
		inContext.ClearBufferUint(mDispatchArguments);
		inContext.AddUAVBarrier(mDispatchArguments);

		inContext.SetPipelineState(mPSOCompactActiveFroxels->Get());
		// TODO: Is it necessary to perform these four calls??
		inContext.SetComputeRootSignature(mCommonRootSignature);

		inContext.SetRootCBV(ResourceBinding::PerInstance, params);

		mView->BindViewConstants(inContext);
		inFrameContext.BindFrameConstants(inContext);

		const Uint3 NumThreads = Uint3(mStats.TotalNumFroxels, 1, 1);
		const Uint3 ThreadGroupSize = Uint3(256, 1, 1);
		inContext.Dispatch(Math::NumberOfThreadGroups(NumThreads, ThreadGroupSize));
	}
}

void Froxelizer::AssignLightsToFroxels(CommandContext& inContext, const FrameContext& inFrameContext, bool inAssignToActiveFroxels) const
{
	{
		NCR_PROFILE_GPU_SCOPE("Assign Lights", inContext);

		inContext.AddBarrier(mFroxelAABBs, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
		inContext.AddBarrier(mLightIndices, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		inContext.AddBarrier(mFroxelRecords, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
		inContext.AddBarrier(mLightListIndexCounter, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);

		if (inAssignToActiveFroxels)
		{
			inContext.AddBarrier(mActiveFroxelIndices, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
			inContext.AddBarrier(mDispatchArguments, D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT);


			inContext.AddBarrier(mProcessedFroxelFlags, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
			inContext.ClearBufferUint(mProcessedFroxelFlags);
			inContext.AddUAVBarrier(mProcessedFroxelFlags);
		}

		inContext.SetPipelineState(inAssignToActiveFroxels ? mPSOAssignLightsActive->Get() : mPSOAssignLights->Get());
		inContext.SetComputeRootSignature(mCommonRootSignature);

		inContext.ClearBufferUint(mLightListIndexCounter);
		inContext.AddUAVBarrier(mLightListIndexCounter);

		inContext.SetRootCBV(ResourceBinding::PerInstance, mFroxelizerBuffer->GetSRV());
		mView->BindViewConstants(inContext);
		inFrameContext.BindFrameConstants(inContext);

		// Dispatch one thread group for each froxel that we want to process
		if (inAssignToActiveFroxels)
			inContext.ExecuteIndirect(mDevice->GetDispatchCommandSignature(), 1, mDispatchArguments, 0);
		else
			inContext.Dispatch(mStats.TotalNumFroxels, 1, 1);
	}

	// Readback froxel records for debugging
	{
		NCR_PROFILE_GPU_SCOPE("Readback", inContext);

		inContext.AddBarrier(mFroxelRecords, D3D12_RESOURCE_STATE_COPY_SOURCE);
		inContext.AddBarrier(mDispatchArguments, D3D12_RESOURCE_STATE_COPY_SOURCE);
		const Buffer* readback = mReadbackSlots[mCurrentSlot % cFrameLatency].ReadbackBuffer;
		uint64_t size = mFroxelRecords->GetSize();
		inContext.CopyBuffer(readback, 0, mFroxelRecords, 0, size);
		uint64_t dest_offset = size;
		size = mDispatchArguments->GetSize();
		inContext.CopyBuffer(readback, dest_offset, mDispatchArguments, 0, size);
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

		const Uint3* args = (const Uint3*)(readback.ReadbackBuffer->GetMappedData() + mStats.TotalNumFroxels * sizeof(FroxelRecord));
		mStats.DispatchArgs = args[0];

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
