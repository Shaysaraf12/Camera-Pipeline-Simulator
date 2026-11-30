#include "PerformanceMonitor.h"
#include <iostream>

void PerformanceMonitor::start()
{
    startTime = std::chrono::steady_clock::now();
}

double PerformanceMonitor::stop()
{
    auto endTime = std::chrono::steady_clock::now();

    std::chrono::duration<double, std::milli> elapsed =
        endTime - startTime;

    return elapsed.count();
}

void PerformanceMonitor::recordFrame(double processingTime)
{
    if (frameCount == 0 || processingTime < minTime)
        minTime = processingTime;

    if (processingTime > maxTime)
        maxTime = processingTime;

    frameCount++;
    totalProcessingTime += processingTime;

    if (processingTime > 1000.0 / 30)
        missedDeadlines++;
}

void PerformanceMonitor::printSummary() const
{
    if (frameCount == 0)
        return;

    double averageTime = totalProcessingTime / frameCount;
    double averageFPS = 1000.0 / averageTime;

    std::cout << "\n--- Performance Summary ---\n";
    std::cout << "Total Frames: " << frameCount << std::endl;
    std::cout << "Average Time: " << averageTime << " ms\n";
    std::cout << "Min Time: " << minTime << " ms\n";
    std::cout << "Max Time: " << maxTime << " ms\n";
    std::cout << "Average FPS: " << averageFPS << std::endl;
    std::cout << "Missed Deadlines: " << missedDeadlines << std::endl;

    if (latencyCount > 0) {
    double averageLatency = totalLatency / latencyCount;

    std::cout << "\n--- Latency Summary ---\n";
    std::cout << "Average Latency: " << averageLatency << " ms\n";
    std::cout << "Min Latency: " << minLatency << " ms\n";
    std::cout << "Max Latency: " << maxLatency << " ms\n";
   }
}

void PerformanceMonitor::recordLatency(double latency)
{
    if (latencyCount == 0 || latency < minLatency)
        minLatency = latency;

    if (latency > maxLatency)
        maxLatency = latency;

    latencyCount++;
    totalLatency += latency;
}

double PerformanceMonitor::getAverageProcessingTime() const
{
    return frameCount > 0 ? totalProcessingTime / frameCount : 0;
}

double PerformanceMonitor::getAverageLatency() const
{
    return latencyCount > 0 ? totalLatency / latencyCount : 0;
}

double PerformanceMonitor::getAverageFPS() const
{
    double avg = getAverageProcessingTime();
    return avg > 0 ? 1000.0 / avg : 0;
}

int PerformanceMonitor::getMissedDeadlines() const
{
    return missedDeadlines;
}

int PerformanceMonitor::getFrameCount() const
{
    return frameCount;
}