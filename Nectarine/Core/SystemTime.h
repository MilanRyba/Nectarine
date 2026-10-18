#pragma once
#include <cstdint>

class SystemTime
{
public:
	static void Initialize();

	static int64_t GetCurrentTick();

	static inline double TicksToSeconds(int64_t inTickCount)
	{
		return inTickCount * sCpuTickDelta;
	}

	static inline double TicksToMilliseconds(int64_t inTickCount)
	{
		return inTickCount * sCpuTickDelta * 1000;
	}

private:
	static inline double sCpuTickDelta; ///< The amount of time that elapses between tick of the performance counter
};

class CpuTimer
{
public:
	CpuTimer()
	{
		Reset();
	}

	void Start()
	{
		if (mStartTick == 0)
			mStartTick = SystemTime::GetCurrentTick();
	}

	void Stop()
	{
		if (mStartTick == 0)
			return;

		mElapsedTicks += SystemTime::GetCurrentTick() - mStartTick;
		mStartTick = 0;
	}

	void Reset()
	{
		mStartTick = 0;
		mElapsedTicks = 0;
	}

	/// Return the total elapsed time in seconds.
	double GetTime() const
	{
		return SystemTime::TicksToSeconds(mElapsedTicks);
	}

private:
	int64_t mStartTick;
	int64_t mElapsedTicks;
};
