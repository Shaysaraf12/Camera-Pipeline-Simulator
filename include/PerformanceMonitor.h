#pragma once

#include <chrono>

class PerformanceMonitor {
private:
    std::chrono::steady_clock::time_point startTime;

    double totalProcessingTime = 0;
    double minTime = 0;
    double maxTime = 0;
    double totalLatency = 0;
    double minLatency = 0;
    double maxLatency = 0;
    int missedDeadlines = 0;
    int frameCount = 0;
    int latencyCount = 0;

public:

    void start();
    void recordFrame(double processingTime);
    void recordLatency(double latency);
    void printSummary() const;

    double getAverageProcessingTime() const;
    double getAverageLatency() const;
    double getAverageFPS() const;
    double stop();


    int getMissedDeadlines() const;
    int getFrameCount() const;
};