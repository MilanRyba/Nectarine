#pragma once

#include <Nectarine/RHI/Buffer.h>

extern class Profiler gProfiler;

#define PROFILE_CPU_SCOPE(...) CPUProfileScope NCR_CONCAT(profiler, __COUNTER__)(__FUNCTION__, __FILE__, __LINE__, __VA_ARGS__)

struct ProfilerEvent
{
	const char* Name = nullptr; ///< Name of the event
	const char* FileName = nullptr; ///< Name of the file where the event was started
	uint32_t Line = 0; ///< Line number on which the event started

	bool EventStarted = false;
	bool EventFinished = false;
	bool CPUProfile = false;
	bool Active = false;
	bool DrawEventTiming = false;

	uint64_t StartTime = 0;
	uint64_t EndTime = 0;

	static const uint64_t HistorySize = 64;
	double TimeSamples[HistorySize] = {};
	uint64_t CurrentSample;

	double AverageTime = 0.0;
	double MaxTime = 0.0;
};

/*
class GPUProfiler
{
public:
	void Initialize(Device* inDevice, uint32_t inMaxProfiles);

	

private:
	ComPtr<ID3D12QueryHeap> mQueryHeap;
	Ref<Buffer> mReadbackBuffers[2];
	uint32_t mMaxProfiles = 0;

	std::vector<ProfilerEvent> mEvents; ///< Every event that was recorded during a frame
};
*/

class Profiler
{
public:
	// TODO: Configure max number of samples we remember and the sample history
	void Initialize();
	void Shutdown();

	void BeginEvent(ID3D12GraphicsCommandList* inCommandList, const char* inName, const char* inFileName, uint32_t inLine);
	void EndEvent(ID3D12GraphicsCommandList* inCommandList);

	uint32_t BeginCPUEvent(const char* inName, const char* inFileName, uint32_t inLine);
	void EndCPUEvent(uint32_t inEventIdx);

	/// Process timings from previous frame and display profiler UI
	void Tick();

	void DrawUI();

private:
	void ProcessEvent(ProfilerEvent& inData, uint32_t inIdx, double inTicksToMs);

	uint64_t mFrameIdx = 0;

	std::vector<ProfilerEvent> mEvents; ///< Every GPU event that was recorded during a frame
	std::vector<ProfilerEvent> mCPUEvents; ///< Every CPU event that was recorded during a frame

	uint32_t mNumEvents;
	uint32_t mNumCPUEvents;
};

struct CPUProfileScope
{
	CPUProfileScope(const char* inFunctionName, const char* inFileName, uint32_t inLine);
	CPUProfileScope(const char* inFunctionName, const char* inFileName, uint32_t inLine, const char* inName);
	~CPUProfileScope();

private:
	uint32_t mIdx = uint32_t(-1);
};
