#include "Pch.h"
#include "Profiler.h"
#include "FileSystem.h"

#include "Nectarine/RHI/Device.h"

#include "imgui.h"

Profiler gProfiler;

static const uint32_t MaxProfiles = 64;

/*
void GPUProfiler::Initialize(Device* inDevice, uint32_t inMaxProfiles)
{
	mMaxProfiles = inMaxProfiles;

	D3D12_QUERY_HEAP_DESC desc = {};
	desc.Count = mMaxProfiles * 2;
	desc.NodeMask = 0;
	desc.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
	NCR_DX12(inDevice->GetDevice()->CreateQueryHeap(&desc, IID_PPV_ARGS(&mQueryHeap)));

	// Create readback buffers
	// mReadbackBuffers[0] = inDevice->CreateBuffer(BufferSettings::CreateReadback(), "Query Readback buffer 0");
	// mReadbackBuffers[1] = inDevice->CreateBuffer(BufferSettings::CreateReadback(), "Query Readback buffer 1");

	mEvents.resize(mMaxProfiles);
}

void GPUProfiler::BeginEvent(ID3D12GraphicsCommandList* inCommandList, const char* inName, const char* inFileName, uint32_t inLine)
{
	ProfilerEvent& event = mEvents.emplace_back();
	event.Name = inName;
	event.FileName = GetFileName(inFileName).data();
	event.Line = inLine;

	const uint32_t start_idx = 0;
	inCommandList->EndQuery(mQueryHeap.Get(), D3D12_QUERY_TYPE_TIMESTAMP, start_idx);
}

void GPUProfiler::EndEvent(ID3D12GraphicsCommandList* inCommandList)
{
}
*/

void Profiler::Initialize()
{
	mEvents.resize(MaxProfiles);
	mCPUEvents.resize(MaxProfiles);
}

void Profiler::Shutdown()
{
	mEvents.clear();
	mCPUEvents.clear();
}

void Profiler::BeginEvent(ID3D12GraphicsCommandList* inCommandList, const char* inName, const char* inFileName, uint32_t inLine)
{
}

void Profiler::EndEvent(ID3D12GraphicsCommandList* inCommandList)
{
}

uint32_t Profiler::BeginCPUEvent(const char* inName, const char* inFileName, uint32_t inLine)
{
	NCR_ASSERT(inName != nullptr);

	uint32_t event_idx = uint32_t(-1);
	for (uint32_t i = 0; i < MaxProfiles; i++)
	{
		if (mCPUEvents[i].Name == inName)
		{
			event_idx = i;
			break;
		}
	}

	if (event_idx == uint32_t(-1))
	{
		NCR_ASSERT(mNumCPUEvents < MaxProfiles);
		event_idx = mNumCPUEvents++;
		mCPUEvents[event_idx].Name = inName;
		mCPUEvents[event_idx].FileName = GetFileName(inFileName).data();
		mCPUEvents[event_idx].Line = inLine;
	}

	ProfilerEvent& event = mCPUEvents[event_idx];
	NCR_ASSERT(event.EventStarted == false);
	NCR_ASSERT(event.EventFinished == false);
	event.CPUProfile = true;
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

void Profiler::Tick()
{
	uint64_t frequency = 0;
	QueryPerformanceFrequency((LARGE_INTEGER*)&frequency);
	const float TicksToMs = 1000.0f / frequency;
	
	for (uint32_t i = 0; i < mNumCPUEvents; i++)
	{
		ProcessEvent(mCPUEvents[i], i, TicksToMs);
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

void Profiler::ProcessEvent(ProfilerEvent& inEvent, uint32_t inIdx, double inTicksToMs)
{
	inEvent.EventFinished = false;

	if (!inEvent.Active)
	{
		inEvent.DrawEventTiming = false;
		return;
	}

	double time = 0.0;
	if (inEvent.CPUProfile)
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

CPUProfileScope::CPUProfileScope(const char* inFunctionName, const char* inFileName, uint32_t inLine)
{
	mIdx = gProfiler.BeginCPUEvent(inFunctionName, inFileName, inLine);
}

CPUProfileScope::CPUProfileScope(const char* inFunctionName, const char* inFileName, uint32_t inLine, const char* inName)
{
	mIdx = gProfiler.BeginCPUEvent(inName, inFileName, inLine);
}

CPUProfileScope::~CPUProfileScope()
{
	gProfiler.EndCPUEvent(mIdx);
}
