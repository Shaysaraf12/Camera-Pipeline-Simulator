#include "PerformanceMonitor.h"

#include <iostream>

PerformanceMonitor::PerformanceMonitor(double targetFps)
    : targetFps(targetFps)
{
}

void PerformanceMonitor::beginRun(Clock::time_point start)
{
    runStart = start;
    runEnd = start;
}

void PerformanceMonitor::endRun()
{
    runEnd = Clock::now();
}

void PerformanceMonitor::recordFrame(double processingMs, double latencyMs)
{
    if (frameCount == 0 || processingMs < minProcessing)
        minProcessing = processingMs;
    if (processingMs > maxProcessing)
        maxProcessing = processingMs;

    if (frameCount == 0 || latencyMs < minLatency)
        minLatency = latencyMs;
    if (latencyMs > maxLatency)
        maxLatency = latencyMs;

    if (processingMs > 1000.0 / targetFps)
        missedDeadlines++;

    totalProcessing += processingMs;
    totalLatency += latencyMs;
    frameCount++;
}

double PerformanceMonitor::getRunSeconds() const
{
    return std::chrono::duration<double>(runEnd - runStart).count();
}

double PerformanceMonitor::getThroughputFPS() const
{
    double seconds = getRunSeconds();
    return seconds > 0 ? frameCount / seconds : 0;
}

double PerformanceMonitor::getAverageProcessingTime() const
{
    return frameCount > 0 ? totalProcessing / frameCount : 0;
}

double PerformanceMonitor::getAverageLatency() const
{
    return frameCount > 0 ? totalLatency / frameCount : 0;
}

void PerformanceMonitor::printSummary() const
{
    if (frameCount == 0)
    {
        std::cout << "No frames were processed.\n";
        return;
    }

    std::cout << "\n--- Performance Summary ---\n"
              << "Frames processed:  " << frameCount << '\n'
              << "Run time:          " << getRunSeconds() << " s\n"
              << "Throughput FPS:    " << getThroughputFPS()
              << " (target " << targetFps << ")\n"
              << "Processing time:   avg " << getAverageProcessingTime()
              << " ms | min " << minProcessing
              << " | max " << maxProcessing << '\n'
              << "Latency:           avg " << getAverageLatency()
              << " ms | min " << minLatency
              << " | max " << maxLatency << '\n'
              << "Missed deadlines:  " << missedDeadlines << '\n';
}
