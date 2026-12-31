#pragma once

#include <Nectarine/RHI/Buffer.h>
#include <Nectarine/RHI/Context.h>

#include <span>

extern class GPUProfiler gGPUProfiler;
extern class CPUProfiler gCPUProfiler;

#define NCR_UPDATE_PROFILERS() gGPUProfiler.Update(); gCPUProfiler.Update();
#define NCR_DRAW_PROFILERS() gGPUProfiler.DrawUI(); gCPUProfiler.DrawUI();

#define NCR_PROFILE_GPU_SCOPE(...) GPUProfileScope NCR_CONCAT(profiler, __COUNTER__)(__VA_ARGS__)
#define NCR_PROFILE_CPU_SCOPE(...) CPUProfileScope NCR_CONCAT(profiler, __COUNTER__)(__VA_ARGS__)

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

	static const uint32_t kHistorySize = 64;
	float mHistory[kHistorySize];
private:
	float mAverage;
	float mMaximum;
};

struct EventData
{
	EventData() = default;

	std::string mName;
	uint32_t mIdx;
	int64_t mStart = 0;
	int64_t mEnd = 0;

	TimingHistory mHistory;

	void AfterRecord()
	{
		mStart = mEnd = std::numeric_limits<int64_t>::max();
	}

	bool WasRecordedThisFrame() const
	{
		return mStart != std::numeric_limits<int64_t>::max() && mEnd != std::numeric_limits<int64_t>::max();
	}
};

class GPUProfiler
{
public:
	void Initialize(Device* inDevice);
	void Shutdown();

	uint32_t BeginEvent(std::string_view inName, CommandContext* inContext);
	void EndEvent(uint32_t inEventIdx, CommandContext* inContext);

	/// Process timings from the previous frame.
	/// Call at the beginning of a frame.
	void Update();

	void DrawUI();

private:
	EventData* GetEvent(std::string_view inName)
	{
		auto it = mLUT.find(inName);
		if (it != mLUT.end())
			return it->second;

		NCR_ASSERT(mNumEvents < mEvents.size());
		uint32_t idx = mNumEvents++;

		EventData& event = mEvents[idx];
		event.mName = inName;
		event.mIdx = idx;
		mLUT[inName] = &event;
		return &event;
	}

	class QueryHeap
	{
	public:
		void Initialize(Device* inDevice, CommandQueue* inQueue, uint32_t inMaxQueries, uint32_t inFrameLatency);
		void Shutdown();

		uint32_t RecordQuery(CommandContext* inContext);
		void Resolve(uint32_t inFrameIndex);
		void Reset(uint32_t inFrameIndex);

		bool IsFrameComplete(uint32_t inFrameIndex);
		void WaitForResolvedFrame(uint32_t inFrameIndex);

		std::span<const uint64_t> GetQueryData(uint32_t inFrameIndex) const
		{
			uint32_t offset = inFrameIndex % mFrameLatency;
			return mReadbackData.subspan(offset * mMaxQueries, mMaxQueries);
		}

	private:
		ComPtr<ID3D12QueryHeap> mQueryHeap = nullptr;
		std::vector<ComPtr<ID3D12CommandAllocator>> mCommandAllocators;
		ComPtr<ID3D12GraphicsCommandListX> mCommandList = nullptr; ///< Command list to resolve queries.
		ID3D12CommandQueue* mResolveQueue = nullptr;
		ComPtr<ID3D12Fence> mResolveFence = nullptr;
		HANDLE mResolveWaitEvent = nullptr;
		uint64_t mLastCompletedValue = 0;

		Ref<Buffer> mReadbackBuffer;
		std::span<const uint64_t> mReadbackData;

		uint32_t mQueryIndex;
		uint32_t mMaxQueries;
		uint32_t mFrameLatency;
	};

	Device* mDevice = nullptr;
	QueryHeap mQueryHeap;

	std::vector<EventData> mEvents;
	std::unordered_map<std::string_view, EventData*> mLUT;
	uint32_t mNumEvents = 0;

	uint32_t mFrameIndex = 0;
	uint32_t mFrameToReadback = 0;
	double mGPUTickDelta = 0.0;
	bool mIsPaused = false;
};

class CPUProfiler
{
public:
	void Initialize();

	uint32_t BeginEvent(std::string_view inName);
	void EndEvent(uint32_t inEventIdx);

	/// Process timings from the previous frame.
	/// Call at the beginning of a frame.
	void Update();

	void DrawUI();

private:
	EventData* GetEvent(std::string_view inName)
	{
		auto it = mLUT.find(inName);
		if (it != mLUT.end())
			return it->second;

		NCR_ASSERT(mNumEvents < mEvents.size());
		uint32_t idx = mNumEvents++;

		EventData& event = mEvents[idx];
		event.mName = inName;
		event.mIdx = idx;
		mLUT[inName] = &event;
		return &event;
	}

	std::vector<EventData> mEvents;
	std::unordered_map<std::string_view, EventData*> mLUT;
	uint32_t mNumEvents;

	bool mIsPaused = false;
};

class GPUProfileScope
{
public:
	GPUProfileScope(std::string_view inName, CommandContext& inContext);
	~GPUProfileScope();

private:
	uint32_t mIdx = uint32_t(-1);
	CommandContext* mContext;
};

class CPUProfileScope
{
public:
	CPUProfileScope(std::string_view inName);
	~CPUProfileScope();

private:
	uint32_t mIdx = uint32_t(-1);
};




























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

// class Profiler
// {
// public:
// 	// TODO: Configure max number of samples we remember and the sample history
// 	void Initialize(Device* inDevice);
// 	void Shutdown();
// 
// 	uint32_t BeginEvent(ID3D12GraphicsCommandList* inCommandList, const char* inName);
// 	void EndEvent(ID3D12GraphicsCommandList* inCommandList, uint32_t inEventIdx);
// 
// 	uint32_t BeginCPUEvent(const char* inName);
// 	void EndCPUEvent(uint32_t inEventIdx);
// 
// 	/// Process timings from previous frame.
// 	void ResolvePreviousFrame();
// 
// 	/// Display timings of events from previous frame.
// 	void DrawUI();
// 
// private:
// 	uint32_t GetEventIdx(const char* inName, bool inIsGPU);
// 
// 	void ResolveEvent(ProfilerEvent& inData, uint32_t inIdx, double inTicksToMs);
// 
// 	Device* mDevice = nullptr;
// 	ComPtr<ID3D12QueryHeap> mQueryHeap;
// 	Ref<Buffer> mReadbackBuffers[2];
// 
// 	std::vector<ProfilerEvent> mEvents; ///< Every GPU event that was recorded during a frame
// 	std::vector<ProfilerEvent> mCPUEvents; ///< Every CPU event that was recorded during a frame
// 
// 	uint32_t mNumEvents;
// 	uint32_t mNumCPUEvents;
// };
