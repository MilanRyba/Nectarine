#include "Pch.h"
#include "Profiler.h"
#include "SystemTime.h"

#include "Nectarine/RHI/Device.h"

#include "imgui.h"

static bool sIsPaused = false;

class TimingHistory
{
public:
	TimingHistory()
	{
		for (uint32_t i = 0; i < kHistorySize; i++)
			mHistory[i] = 0.0f;

		mAverage = 0.0f;
		mMaximum = 0.0f;
	}

	void RecordTiming(uint32_t inFrameIndex, float inValue)
	{
		mHistory[inFrameIndex % kHistorySize] = inValue;

		uint32_t valid_count = 0;
		mAverage = 0.0f;
		mMaximum = 0.0f;

		for (float value : mHistory)
		{
			if (value > 0.0f)
			{
				valid_count++;
				mAverage += value;
				mMaximum = Math::Max(mMaximum, value);
			}
		}

		if (valid_count > 0)
			mAverage /= valid_count;
	}

	float GetAverage() const { return mAverage; }
	float GetMaximum() const { return mMaximum; }

private:
	static const uint32_t kHistorySize = 64;
	float mHistory[kHistorySize];
	float mAverage;
	float mMaximum;
};

class EventTree
{
public:
	EventTree(std::string_view inName, EventTree* inParent = nullptr)
		: mName(inName), mParent(inParent) {}

	EventTree* GetChild(std::string_view inName)
	{
		auto it = mLUT.find(inName);
		if (it != mLUT.end())
			return it->second;

		return CreateNewEvent(inName, this);
	}

	void StartTiming()
	{
		mStartTick = SystemTime::GetCurrentTick();
	}

	void StopTiming()
	{
		mEndTick = SystemTime::GetCurrentTick();
	}

	void RecordTimes(uint32_t inFrameIndex)
	{
		if (sIsPaused)
			return;

		mTimingHistory.RecordTiming(inFrameIndex, (float)SystemTime::TicksToMilliseconds(mEndTick - mStartTick));

		for (auto child : mChildren)
			child->RecordTimes(inFrameIndex);

		mStartTick = 0;
		mEndTick = 0;
	}

	void DrawEventTiminigs()
	{
		if (ImGui::TreeNode(mName.c_str()))
		{
			ImGui::Text("%s: %.2f ms (%.2fms max)", mName.c_str(), mTimingHistory.GetAverage(), mTimingHistory.GetMaximum());

			for (auto child : mChildren)
				child->DrawEventTiminigs();

			ImGui::TreePop();
		}
	}



	static void PushEvent(const std::string_view inName, CommandContext* inContext)
	{
		sCurrentEvent = sCurrentEvent->GetChild(inName);
		sCurrentEvent->StartTiming();
	}

	static void PopEvent(CommandContext* inContext)
	{
		sCurrentEvent->StopTiming();
		sCurrentEvent = sCurrentEvent->mParent;
	}

	static void UpdateTimes()
	{
		sRootEvent.RecordTimes(Device::GetFrameIndexUnbound());
	}

	static void DrawUI()
	{
		sRootEvent.DrawEventTiminigs();
	}

private:
	EventTree* CreateNewEvent(std::string_view inName, EventTree* inParent)
	{
		EventTree* event = new EventTree(inName, inParent);
		mChildren.push_back(event);
		mLUT[inName] = event;
		return event;
	}

	std::string mName;
	EventTree* mParent;
	std::vector<EventTree*> mChildren;
	std::unordered_map<std::string_view, EventTree*> mLUT;

	int64_t mStartTick;
	int64_t mEndTick;
	TimingHistory mTimingHistory;

	// static TimingHistory sTotalCpuTime;
	// static TimingHistory sTotalGpuTime;

	static EventTree sRootEvent;
	static EventTree* sCurrentEvent;
};

// TimingHistory EventTree::sTotalCpuTime;
// TimingHistory EventTree::sTotalGpuTime;

EventTree EventTree::sRootEvent("Root");
EventTree* EventTree::sCurrentEvent = &sRootEvent;

void Profiling::Update()
{
	EventTree::UpdateTimes();
}

void Profiling::BeginBlock(std::string_view inName, CommandContext* inContext)
{
	EventTree::PushEvent(inName, inContext);
}

void Profiling::EndBlock(CommandContext* inContext)
{
	EventTree::PopEvent(inContext);
}

void Profiling::DrawUI()
{
	// if (DrawProfiler)
	{
		ImGui::Begin("Profiler");

		ImGui::Checkbox("Pause", &sIsPaused);

		ImGui::Text("CPU Timing");
		ImGui::Separator();

		EventTree::DrawUI();

		ImGui::End();
	}
}














































Profiler gProfiler;

static const uint32_t MaxProfiles = 64;

void Profiler::Initialize(Device* inDevice)
{
	mDevice = inDevice;

	D3D12_QUERY_HEAP_DESC desc = {};
	desc.Count = MaxProfiles * 2;
	desc.NodeMask = 0;
	desc.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
	NCR_DX12(mDevice->GetDevice()->CreateQueryHeap(&desc, IID_PPV_ARGS(&mQueryHeap)));

	// Create readback buffers
	mReadbackBuffers[0] = mDevice->CreateBuffer(BufferSettings::CreateReadback(MaxProfiles * 2 * sizeof(uint64_t)), "Query Readback Buffer 0");
	mReadbackBuffers[1] = mDevice->CreateBuffer(BufferSettings::CreateReadback(MaxProfiles * 2 * sizeof(uint64_t)), "Query Readback Buffer 1");

	mEvents.resize(MaxProfiles);
	mCPUEvents.resize(MaxProfiles);
}

void Profiler::Shutdown()
{
	mEvents.clear();
	mCPUEvents.clear();
}

uint32_t Profiler::BeginEvent(ID3D12GraphicsCommandList* inCommandList, const char* inName)
{
	uint32_t event_idx = GetEventIdx(inName, true);
	ProfilerEvent& event = mEvents[event_idx];

	NCR_ASSERT(event.EventStarted == false);
	NCR_ASSERT(event.EventFinished == false);
	event.Active = true;

	const uint32_t query_start_idx = event_idx * 2;
	inCommandList->EndQuery(mQueryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, query_start_idx);

	event.EventStarted = true;

	return event_idx;
}

void Profiler::EndEvent(ID3D12GraphicsCommandList* inCommandList, uint32_t inEventIdx)
{
	NCR_ASSERT(inEventIdx < mNumEvents);

	ProfilerEvent& event = mEvents[inEventIdx];
	NCR_ASSERT(event.EventStarted == true);
	NCR_ASSERT(event.EventFinished == false);

	const uint32_t query_start_idx = inEventIdx * 2;
	const uint32_t query_end_idx = query_start_idx + 1;
	inCommandList->EndQuery(mQueryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, query_end_idx);

	const uint64_t dst_offset = query_start_idx * sizeof(uint64_t);
	inCommandList->ResolveQueryData(mQueryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, query_start_idx, 2, 
		mReadbackBuffers[mDevice->GetFrameIndex()]->GetResource(), dst_offset);

	event.EventFinished = true;
	event.EventStarted = false;
}

uint32_t Profiler::BeginCPUEvent(const char* inName)
{
	uint32_t event_idx = GetEventIdx(inName, false);
	ProfilerEvent& event = mCPUEvents[event_idx];

	NCR_ASSERT(event.EventStarted == false);
	NCR_ASSERT(event.EventFinished == false);
	event.Active = true;

	QueryPerformanceCounter((LARGE_INTEGER*)(&event.StartTime));

	event.EventStarted = true;

	return event_idx;
}

void Profiler::EndCPUEvent(uint32_t inEventIdx)
{
	NCR_ASSERT(inEventIdx < mNumCPUEvents);

	ProfilerEvent& event = mCPUEvents[inEventIdx];
	NCR_ASSERT(event.EventStarted == true);
	NCR_ASSERT(event.EventFinished == false);

	QueryPerformanceCounter((LARGE_INTEGER*)(&event.EndTime));

	event.EventFinished = true;
	event.EventStarted = false;
}

void Profiler::ResolvePreviousFrame()
{
	uint64_t frequency = 0;
	QueryPerformanceFrequency((LARGE_INTEGER*)&frequency);
	const float TicksToMs = 1000.0f / frequency;
	
	for (uint32_t i = 0; i < mNumCPUEvents; i++)
	{
		ResolveEvent(mCPUEvents[i], i, TicksToMs);
	}
}

void Profiler::DrawUI()
{
	ImGui::Begin("Profiler");

	ImGui::Text("CPU Timing");
	ImGui::Separator();

	for (uint32_t i = 0; i < mNumCPUEvents; i++)
	{
		if (mCPUEvents[i].DrawEventTiming)
			ImGui::Text("%s: %.2f ms (%.2fms max)", mCPUEvents[i].Name, mCPUEvents[i].AverageTime, mCPUEvents[i].MaxTime);
	}

	// ImGui::Text("%s (%.2f ms) [%s - %u]", inEvent.Name, ms, inEvent.FileName, inEvent.Line);

	ImGui::End();
}

uint32_t Profiler::GetEventIdx(const char* inName, bool inIsGPU)
{
	NCR_ASSERT(inName != nullptr);

	uint32_t& num_events = inIsGPU ? mNumEvents : mNumCPUEvents;
	std::vector<ProfilerEvent>& events = inIsGPU ? mEvents : mCPUEvents;

	uint32_t event_idx = uint32_t(-1);
	for (uint32_t i = 0; i < num_events; i++)
	{
		if (events[i].Name == inName)
		{
			event_idx = i;
			break;
		}
	}

	if (event_idx == uint32_t(-1))
	{
		// Didn't find this event, register it if there is still room
		NCR_ASSERT(num_events < MaxProfiles);

		event_idx = num_events++;
		events[event_idx].Name = inName;
		events[event_idx].CPUEvent = !inIsGPU;
	}

	return event_idx;
}

void Profiler::ResolveEvent(ProfilerEvent& inEvent, uint32_t inIdx, double inTicksToMs)
{
	inEvent.EventFinished = false;

	if (!inEvent.Active)
	{
		inEvent.DrawEventTiming = false;
		return;
	}

	double time = 0.0;
	if (inEvent.CPUEvent)
	{
		time = inTicksToMs * (double)(inEvent.EndTime - inEvent.StartTime);
	}

	inEvent.TimeSamples[inEvent.CurrentSample] = time;
	inEvent.CurrentSample = (inEvent.CurrentSample + 1) % ProfilerEvent::HistorySize;

	double max_time = 0.0;
	double avg_time = 0.0;
	uint32_t num_avg_samples = 0;
	for (uint32_t i = 0; i < ProfilerEvent::HistorySize; i++)
	{
		if (inEvent.TimeSamples[i] <= 0.0)
			continue;

		max_time = Math::Max(max_time, inEvent.TimeSamples[i]);
		avg_time += inEvent.TimeSamples[i];
		num_avg_samples++;
	}

	if (num_avg_samples > 0)
		avg_time /= (double)num_avg_samples;

	inEvent.MaxTime = max_time;
	inEvent.AverageTime = avg_time;
	inEvent.Active = false;
	inEvent.DrawEventTiming = true;
}

// ProfileScope::ProfileScope(ID3D12GraphicsCommandList* inCommandList, const char* inName)
// 	: mCommandList(inCommandList)
// {
// 	mIdx = gProfiler.BeginEvent(inCommandList, inName);
// }
// 
// ProfileScope::~ProfileScope()
// {
// 	gProfiler.EndEvent(mCommandList, mIdx);
// }
// 
// CPUProfileScope::CPUProfileScope(const char* inName)
// {
// 	mIdx = gProfiler.BeginCPUEvent(inName);
// }
// 
// CPUProfileScope::~CPUProfileScope()
// {
// 	gProfiler.EndCPUEvent(mIdx);
// }
// 