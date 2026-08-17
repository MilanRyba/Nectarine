#include "Pch.h"
#include "Timer.h"

double Time::mSecondsPerCount = 0.0;
double Time::mDeltaTime = 0.0;

__int64 Time::mBaseTime = 0;
__int64 Time::mPausedTime = 0;
__int64 Time::mStopTime = 0;
__int64 Time::mPreviousTime = 0;
__int64 Time::mCurrentTime = 0;

bool Time::mIsStopped = false;

float Time::TotalTime()
{
    if (mIsStopped)
        return (float)(((mStopTime - mPausedTime) - mBaseTime) * mSecondsPerCount);
    else
        return (float)(((mCurrentTime - mPausedTime) - mBaseTime) * mSecondsPerCount);
}

float Time::DeltaTime()
{
    return (float)mDeltaTime;
}

void Time::Reset()
{
    __int64 counts_per_second;
    QueryPerformanceFrequency((LARGE_INTEGER*)&counts_per_second);
    mSecondsPerCount = 1.0 / (double)counts_per_second;

    __int64 current_time;
    QueryPerformanceCounter((LARGE_INTEGER*)&current_time);

    mBaseTime = current_time;
    mPreviousTime = current_time;
    mStopTime = 0;
    mIsStopped = false;
}

void Time::Start()
{
    // If the timer is not stopped, do nothing.
    if (!mIsStopped)
        return;

    __int64 current_time;
    QueryPerformanceCounter((LARGE_INTEGER*)&current_time);

    // Accumulate the time elapsed since the stopping the timer
    //
    //                     |<-------d------->|
    // ----*---------------*-----------------*------------> time
    //  mBaseTime       mStopTime       current_time

    mPausedTime += current_time - mStopTime;

    mPreviousTime = current_time;
    mStopTime = 0;
    mIsStopped = false;
}

void Time::Stop()
{
    // If the timer is already stopped, do nothing.
    if (mIsStopped)
        return;

    __int64 current_time;
    QueryPerformanceCounter((LARGE_INTEGER*)&current_time);

    // Store the time when we stopped
    mStopTime = current_time;
    mIsStopped = true;
}

void Time::Tick()
{
    if (mIsStopped)
    {
        mDeltaTime = 0.0f;
        return;
    }

    // Get time for this frame
    __int64 current_time;
    QueryPerformanceCounter((LARGE_INTEGER*)&current_time);
    mCurrentTime = current_time;

    // Calculate time difference between this frame and the previous one
    mDeltaTime = (mCurrentTime - mPreviousTime) * mSecondsPerCount;

    // Store the time value for next frame
    mPreviousTime = mCurrentTime;

    // Keep delta time non-negative
    mDeltaTime = mDeltaTime < 0.0f ? 0.0f : mDeltaTime;
}
