#include "Pch.h"
#include "Profiler.h"
#include "FileSystem.h"

#include "Nectarine/RHI/Device.h"

#include "imgui.h"

// GPUProfiler gGPUProfiler;
CPUProfiler gCPUProfiler;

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

void CPUProfiler::BeginEvent(const char* inName, const char* inFileName, uint32_t inLine)
{
	mEventStack.push(mEvents.size());

	ProfilerEvent& event = mEvents.emplace_back();
	event.Name = inName;
	event.FileName = GetFileName(inFileName).data();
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
	uint64_t frequency = 0;
	QueryPerformanceFrequency((LARGE_INTEGER*)&frequency);
	const float TicksToMs = 1000.0f / frequency;
	
	// ImGui::Begin("Profiler");
	// 
	// for (const ProfilerEvent& event : mEvents)
	// {
	// 	float ms = TicksToMs * (float)(event.EndTime - event.StartTime);
	// 	ImGui::Text("%s (%.2f ms) [%s - %u]", event.Name, ms, event.FileName, event.Line);
	// }
	// 
	// ImGui::End();

	mEvents.clear();
}

CPUProfileScope::CPUProfileScope(const char* inFunctionName, const char* inFileName, uint32_t inLine)
{
	gCPUProfiler.BeginEvent(inFunctionName, inFileName, inLine);
}

CPUProfileScope::CPUProfileScope(const char* inFunctionName, const char* inFileName, uint32_t inLine, const char* inName)
{
	gCPUProfiler.BeginEvent(inName, inFileName, inLine);
}

CPUProfileScope::~CPUProfileScope()
{
	gCPUProfiler.EndEvent();
}
