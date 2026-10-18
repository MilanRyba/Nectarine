#include "Pch.h"
#include "SystemTime.h"

void SystemTime::Initialize()
{
    LARGE_INTEGER counts_per_second;
    QueryPerformanceFrequency(&counts_per_second);
    sCpuTickDelta = 1.0 / static_cast<double>(counts_per_second.QuadPart);
}

int64_t SystemTime::GetCurrentTick()
{
    LARGE_INTEGER current_tick;
    QueryPerformanceCounter(&current_tick);
    return static_cast<int64_t>(current_tick.QuadPart);
}
