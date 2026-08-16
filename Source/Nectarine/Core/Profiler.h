#pragma once

#include <stack>
#include <Nectarine/RHI/Buffer.h>

// extern class GPUProfiler gGPUProfiler;
extern class CPUProfiler gCPUProfiler;

#define PROFILE_CPU_SCOPE(...) CPUProfileScope NCR_CONCAT(profiler, __COUNTER__)(__FUNCTION__, __FILE__, __LINE__, __VA_ARGS__)

struct ProfilerEvent
{
	const char* Name = nullptr; ///< Name of the event
	const char* FileName = nullptr; ///< Name of the file where the event was started
	uint32_t Line = 0; ///< Line number on which the event started

	uint64_t StartTime = 0;
	uint64_t EndTime = 0;
};

/*
class GPUProfiler
{
public:
	void Initialize(Device* inDevice, uint32_t inMaxProfiles);

	void BeginEvent(ID3D12GraphicsCommandList* inCommandList, const char* inName, const char* inFileName, uint32_t inLine);
	void EndEvent(ID3D12GraphicsCommandList* inCommandList);

private:
	ComPtr<ID3D12QueryHeap> mQueryHeap;
	Ref<Buffer> mReadbackBuffers[2];
	uint32_t mMaxProfiles = 0;

	std::vector<ProfilerEvent> mEvents; ///< Every event that was recorded during a frame
};
*/

class CPUProfiler
{
public:
	void BeginEvent(const char* inName, const char* inFileName, uint32_t inLine);
	void EndEvent();

	void DrawProfilerEvents();

private:
	std::stack<uint32_t> mEventStack; ///< Event indices for accessing events
	std::vector<ProfilerEvent> mEvents; ///< Every event that was recorded during a frame
};

struct CPUProfileScope
{
	CPUProfileScope(const char* inFunctionName, const char* inFileName, uint32_t inLine);
	CPUProfileScope(const char* inFunctionName, const char* inFileName, uint32_t inLine, const char* inName);
	~CPUProfileScope();
};
