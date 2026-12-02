#pragma once

#include <chrono>

using Clock = std::chrono::steady_clock;

// Milliseconds that passed since `start`.
inline double msSince(Clock::time_point start)
{
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}
