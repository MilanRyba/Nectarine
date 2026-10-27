#include "Pch.h"
#include "Profiler.h"
#include "SystemTime.h"

#include "Nectarine/RHI/Device.h"
#include "Nectarine/RHI/Fence.h"

#include "Nectarine/Math/MathHelper.h"

#include "imgui.h"

GPUProfiler gGPUProfiler;
CPUProfiler gCPUProfiler;

static const uint32_t MaxProfiles = 64;

void GPUProfiler::Initialize(Device* inDevice)
{
	mDevice = inDevice;

	uint64_t gpu_frequency;
	mDevice->GetGraphicsQueue()->GetQueue()->GetTimestampFrequency(&gpu_frequency);
	mGPUTickDelta = 1.0 / static_cast<double>(gpu_frequency);

	mQueryHeap.Initialize(mDevice, mDevice->GetGraphicsQueue(), MaxProfiles, 2);

	mEvents.resize(MaxProfiles);
	mNumEvents = 0;

	mFrameIndex = 0;
}

uint32_t GPUProfiler::BeginEvent(std::string_view inName, CommandContext* inContext)
{
	if (mIsPaused)
		return uint32_t(-1);

	EventData* event = GetEvent(inName);
	event->mStart = mQueryHeap.RecordQuery(inContext);
	return event->mIdx;
}

void GPUProfiler::EndEvent(uint32_t inEventIdx, CommandContext* inContext)
{
	if (mIsPaused)
		return;

	NCR_ASSERT(inEventIdx < mNumEvents);

	EventData& event = mEvents[inEventIdx];
	event.mEnd = mQueryHeap.RecordQuery(inContext);
}

void GPUProfiler::Update()
{
	if (mIsPaused)
		return;

	// Wait if timestamps from the previous frame haven't been resolved yet
	mQueryHeap.WaitForResolvedFrame(mFrameIndex);

	while (mFrameToReadback < mFrameIndex)
	{
		std::span<const uint64_t> queries = mQueryHeap.GetQueryData(mFrameToReadback);
		for (uint32_t i = 0; i < mNumEvents; i++)
		{
			EventData& event = mEvents[i];
			uint64_t start = queries[event.mStart];
			uint64_t end = queries[event.mEnd];
			event.mHistory.RecordTiming(mFrameToReadback, static_cast<float>(1000.0 * mGPUTickDelta * (end - start)));
		}

		mFrameToReadback++;
	}

	mQueryHeap.Resolve(mFrameIndex);

	mFrameIndex++;
	mQueryHeap.Reset(mFrameIndex);
}

void GPUProfiler::DrawUI()
{
	ImGui::Begin("Profiler");

	ImGui::Checkbox("Pause Profiler", &mIsPaused);

	ImGui::Text("GPU Timing");
	ImGui::Separator();

	for (uint32_t i = 0; i < mNumEvents; i++)
	{
		const EventData& event = mEvents[i];
		ImGui::Text("%s: %.2f ms (%.2fms max)", event.mName.c_str(), event.mHistory.GetAverage(), event.mHistory.GetMaximum());
	}

	ImGui::End();
}


void CPUProfiler::Initialize()
{
	mEvents.resize(MaxProfiles);
	mNumEvents = 0;
}

uint32_t CPUProfiler::BeginEvent(std::string_view inName)
{
	EventData* event = GetEvent(inName);
	event->mStart = SystemTime::GetCurrentTick();

	return event->mIdx;
}

void CPUProfiler::EndEvent(uint32_t inEventIdx)
{
	NCR_ASSERT(inEventIdx < mNumEvents);

	EventData& event = mEvents[inEventIdx];
	event.mEnd = SystemTime::GetCurrentTick();
}

void CPUProfiler::Update()
{
	if (mIsPaused)
		return;

	for (uint32_t i = 0; i < mNumEvents; i++)
	{
		EventData& event = mEvents[i];
		event.mHistory.RecordTiming(Device::GetFrameIndexUnbound(), 
			(float)SystemTime::TicksToMilliseconds(event.mEnd - event.mStart));

		event.mStart = 0;
		event.mEnd = 0;
	}
}

void CPUProfiler::DrawUI()
{
	// if (DrawProfiler)
	{
		ImGui::Begin("Profiler");


		ImGui::Text("CPU Timing");
		ImGui::SameLine();
		ImGui::Checkbox("Pause", &mIsPaused);
		ImGui::Separator();

		for (uint32_t i = 0; i < mNumEvents; i++)
		{
			EventData& event = mEvents[i];
			ImGui::Text("%s: %.2f ms (%.2fms max)", event.mName.c_str(), event.mHistory.GetAverage(), event.mHistory.GetMaximum());
		}

		ImGui::End();
	}
}

CPUProfileScope::CPUProfileScope(std::string_view inName)
{
	mIdx = gCPUProfiler.BeginEvent(inName);
}

CPUProfileScope::~CPUProfileScope()
{
	gCPUProfiler.EndEvent(mIdx);
}

GPUProfileScope::GPUProfileScope(std::string_view inName, CommandContext& inContext)
	: mContext(&inContext)
{
	mIdx = gGPUProfiler.BeginEvent(inName, mContext);
}

GPUProfileScope::~GPUProfileScope()
{
	gGPUProfiler.EndEvent(mIdx, mContext);
}

void GPUProfiler::QueryHeap::Initialize(Device* inDevice, CommandQueue* inQueue, uint32_t inMaxQueries, uint32_t inFrameLatency)
{
	mResolveQueue = inQueue->GetQueue();
	mMaxQueries = inMaxQueries;
	mFrameLatency = inFrameLatency;

	D3D12_QUERY_HEAP_DESC desc = {};
	desc.Count = mMaxQueries;
	desc.NodeMask = 0;
	desc.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
	NCR_DX12(inDevice->GetDevice()->CreateQueryHeap(&desc, IID_PPV_ARGS(&mQueryHeap)));

	for (uint32_t i = 0; i < mFrameLatency; i++)
		inDevice->GetDevice()->CreateCommandAllocator(inQueue->GetType(), IID_PPV_ARGS(&mCommandAllocators.emplace_back()));
	inDevice->GetDevice()->CreateCommandList(0, inQueue->GetType(), mCommandAllocators[0].Get(), nullptr, IID_PPV_ARGS(&mCommandList));

	mReadbackBuffer = inDevice->CreateBuffer(BufferSettings::CreateReadback(mMaxQueries * mFrameLatency * sizeof(uint64_t)), 
		"Query Readback Buffer");

	const uint64_t* readback_data = (const uint64_t*)mReadbackBuffer->GetMappedData();
	mReadbackData = std::span<const uint64_t>(readback_data, mMaxQueries * mFrameLatency);

	inDevice->GetDevice()->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&mResolveFence));
	mResolveWaitEvent = CreateEventExA(nullptr, "Resolve Wait Event", false, EVENT_ALL_ACCESS);
	NCR_ASSERT(mResolveWaitEvent != INVALID_HANDLE_VALUE);
}

void GPUProfiler::QueryHeap::Shutdown()
{
	mResolveQueue = nullptr;
	CloseHandle(mResolveWaitEvent);
}

uint32_t GPUProfiler::QueryHeap::RecordQuery(CommandContext* inContext)
{
	uint32_t index = mQueryIndex++;
	NCR_ASSERT(index < mMaxQueries);

	inContext->RecordTimestamp(mQueryHeap.Get(), index);
	return index;
}

void GPUProfiler::QueryHeap::Resolve(uint32_t inFrameIndex)
{
	uint32_t num_queries_to_resolve = Math::Min(mMaxQueries, mQueryIndex);
	uint64_t dest_offset = (inFrameIndex % mFrameLatency) * mMaxQueries;
	mCommandList->ResolveQueryData(mQueryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, 0, num_queries_to_resolve, 
		mReadbackBuffer->GetResource(), dest_offset * sizeof(uint64_t));
	mCommandList->Close();

	ID3D12CommandList* cmd_lists = { mCommandList.Get() };
	mResolveQueue->ExecuteCommandLists(1, &cmd_lists);
	mResolveQueue->Signal(mResolveFence.Get(), inFrameIndex + 1);
}

void GPUProfiler::QueryHeap::Reset(uint32_t inFrameIndex)
{
	mQueryIndex = 0;

	ID3D12CommandAllocator* allocator = mCommandAllocators[inFrameIndex % mFrameLatency].Get();
	allocator->Reset();
	mCommandList->Reset(allocator, nullptr);
}

bool GPUProfiler::QueryHeap::IsFrameComplete(uint32_t inFrameIndex)
{
	if (inFrameIndex <= mLastCompletedValue)
		return true;

	mLastCompletedValue = Math::Max(mLastCompletedValue, mResolveFence->GetCompletedValue());
	return inFrameIndex <= mLastCompletedValue;
}

void GPUProfiler::QueryHeap::WaitForResolvedFrame(uint32_t inFrameIndex)
{
	if (IsFrameComplete(inFrameIndex))
		return;

	NCR_DX12(mResolveFence->SetEventOnCompletion(inFrameIndex, mResolveWaitEvent));
	WaitForSingleObjectEx(mResolveWaitEvent, INFINITE, false);
}
