#pragma once

#include <stack>

extern class CPUProfiler gCPUProfiler;

#define PROFILE_CPU_SCOPE() CPUProfileScope __profiler(__FUNCTION__, __FILE__, __LINE__)

struct ProfilerEvent
{
	const char* Name = nullptr; ///< Name of the event
	const char* FileName = nullptr; ///< Name of the file where the event was started
	uint32_t Line = 0; ///< Line number on which the event started

	uint64_t StartTime = 0;
	uint64_t EndTime = 0;
};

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
	~CPUProfileScope();
};
