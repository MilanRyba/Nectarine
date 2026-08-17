#pragma once

class Time
{
public:
	Time() = default;
	~Time() = default;

	/// Return the time elapsed in seconds since the application's start (or the last call to Reset()) not counting paused time.
	static float TotalTime();

	/// Return the time elapsed between frames in seconds.
	static float DeltaTime();

	/// Reset the timer. This causes total time to start from zero.
	/// Call this method before entering game loop.
	static void Reset();

	/// Unpause the timer.
	static void Start();

	/// Pause the timer. When timer is paused, the returned delta time will be 0.
	static void Stop();

	/// Compute delta time.
	/// Call this method every frame.
	static void Tick();

private:
	static double mSecondsPerCount;
	static double mDeltaTime;

	static __int64 mBaseTime;     // The time when the application started. Or when the last Reset() was called.
	static __int64 mPausedTime;   // Accumulates all the time that passes while the application is paused.
	static __int64 mStopTime;     // The time when application was paused.
	static __int64 mPreviousTime; // Time at the previous frame.
	static __int64 mCurrentTime;  // Time at the current frame.

	static bool mIsStopped;       // Is the timer paused.
};