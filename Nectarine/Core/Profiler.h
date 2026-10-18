#pragma once

#include <Nectarine/RHI/Buffer.h>
#include <Nectarine/RHI/Context.h>

class Profiling
{
public:
	static void Update();

	static void BeginBlock(std::string_view inName, CommandContext* inContext = nullptr);
	static void EndBlock(CommandContext* inContext = nullptr);

	static void DrawUI();
};

#define NCR_PROFILE_SCOPE(...) ProfileScope NCR_CONCAT(profiler, __COUNTER__)(__VA_ARGS__)

class ProfileScope
{
public:
	ProfileScope(const char* inName)
		: mContext(nullptr)
	{
		Profiling::BeginBlock(inName);
	}

	ProfileScope(const char* inName, CommandContext& inContext)
		: mContext(&inContext)
	{
		Profiling::BeginBlock(inName, mContext);
	}

	~ProfileScope()
	{
		Profiling::EndBlock(mContext);
	}

private:
	CommandContext* mContext;
};











































extern class Profiler gProfiler;

// #define PROFILE_GPU_SCOPE(...) ProfileScope NCR_CONCAT(profiler, __COUNTER__)(__VA_ARGS__)
//#define PROFILE_CPU_SCOPE(...) CPUProfileScope NCR_CONCAT(profiler, __COUNTER__)(__VA_ARGS__)

struct ProfilerEvent
{
	const char* Name = nullptr;   ///< Name of the event

	bool EventStarted = false;    ///< Indicates if the event was begun with a call to BeginEvent/BeginCPUEvent.
	bool EventFinished = false;   ///< Indicates if the event was ended with a call to EndEvent/EndCPUEvent, after it was begun.
	bool CPUEvent = false;
	bool Active = false;          ///< Internal flag telling the profiler if the event was recorded this frame.
	bool DrawEventTiming = false; ///< Should the profiler draw timings of this event.

	uint64_t StartTime = 0;
	uint64_t EndTime = 0;

	static const uint64_t HistorySize = 64;
	double TimeSamples[HistorySize] = {};
	uint64_t CurrentSample;

	/// Average and max time over 64 frames.
	double AverageTime = 0.0;
	double MaxTime = 0.0;
};

class Profiler
{
public:
	// TODO: Configure max number of samples we remember and the sample history
	void Initialize(Device* inDevice);
	void Shutdown();

	uint32_t BeginEvent(ID3D12GraphicsCommandList* inCommandList, const char* inName);
	void EndEvent(ID3D12GraphicsCommandList* inCommandList, uint32_t inEventIdx);

	uint32_t BeginCPUEvent(const char* inName);
	void EndCPUEvent(uint32_t inEventIdx);

	/// Process timings from previous frame.
	void ResolvePreviousFrame();

	/// Display timings of events from previous frame.
	void DrawUI();

private:
	uint32_t GetEventIdx(const char* inName, bool inIsGPU);

	void ResolveEvent(ProfilerEvent& inData, uint32_t inIdx, double inTicksToMs);

	Device* mDevice = nullptr;
	ComPtr<ID3D12QueryHeap> mQueryHeap;
	Ref<Buffer> mReadbackBuffers[2];

	std::vector<ProfilerEvent> mEvents; ///< Every GPU event that was recorded during a frame
	std::vector<ProfilerEvent> mCPUEvents; ///< Every CPU event that was recorded during a frame

	uint32_t mNumEvents;
	uint32_t mNumCPUEvents;
};

// struct ProfileScope
// {
// 	ProfileScope(ID3D12GraphicsCommandList* inCommandList, const char* inName);
// 	~ProfileScope();
// 
// private:
// 	ID3D12GraphicsCommandList* mCommandList = nullptr;
// 	uint32_t mIdx = uint32_t(-1);
// };
// 
// struct CPUProfileScope
// {
// 	CPUProfileScope(const char* inName);
// 	~CPUProfileScope();
// 
// private:
// 	uint32_t mIdx = uint32_t(-1);
// };
