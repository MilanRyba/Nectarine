#include "Pch.h"
#include "Profiler.h"

#include "imgui.h"

CPUProfiler gCPUProfiler;

void CPUProfiler::BeginEvent(const char* inName, const char* inFileName, uint32_t inLine)
{
	mEventStack.push(mEvents.size());
	ProfilerEvent& event = mEvents.emplace_back();
	event.Name = inName;
	event.FileName = inFileName;
	event.Line = inLine;
	QueryPerformanceCounter((LARGE_INTEGER*)(&event.StartTime));
}

void CPUProfiler::EndEvent()
{
	NCR_ASSERT(mEventStack.size() > 0);
	ProfilerEvent& event = mEvents[mEventStack.top()];
	mEventStack.pop();
	QueryPerformanceCounter((LARGE_INTEGER*)(&event.EndTime));
}

void CPUProfiler::DrawProfilerEvents()
{
	NCR_ASSERT(mEventStack.empty(), "Not all events were properly closed!");

	uint64_t frequency = 0;
	QueryPerformanceFrequency((LARGE_INTEGER*)&frequency);
	const float TicksToMs = 1000.0f / frequency;

	ImGui::Begin("Profiler");

	for (const ProfilerEvent& event : mEvents)
	{
		float ms = TicksToMs * (float)(event.EndTime - event.StartTime);
		ImGui::Text("%s (%.2f ms) [%s - %u]", event.Name, ms, event.FileName, event.Line);
	}

	ImGui::End();

	mEvents.clear();
}

CPUProfileScope::CPUProfileScope(const char* inFunctionName, const char* inFileName, uint32_t inLine)
{
	gCPUProfiler.BeginEvent(inFunctionName, inFileName, inLine);
}

CPUProfileScope::~CPUProfileScope()
{
	gCPUProfiler.EndEvent();
}
