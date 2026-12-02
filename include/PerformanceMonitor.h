#pragma once

#include "Timing.h"

// Collects statistics about the frames of one camera.
// Only one thread (the pipeline's sink) records into it, so no locking needed.
class PerformanceMonitor {
private:
    double targetFps;

    Clock::time_point runStart;
    Clock::time_point runEnd;

    int frameCount = 0;
    int missedDeadlines = 0;  // frames whose processing took longer than 1/fps

    double totalProcessing = 0;
    double minProcessing = 0;
    double maxProcessing = 0;

    double totalLatency = 0;
    double minLatency = 0;
    double maxLatency = 0;

public:
    explicit PerformanceMonitor(double targetFps = 30.0);

    void beginRun(Clock::time_point start = Clock::now());
    void endRun();

    // processingMs: time spent in the image filters.
    // latencyMs:    time from capture until the frame left the pipeline.
    void recordFrame(double processingMs, double latencyMs);

    int getFrameCount() const { return frameCount; }
    int getMissedDeadlines() const { return missedDeadlines; }
    double getRunSeconds() const;

    // Real FPS: frames that made it through, divided by the run time.
    double getThroughputFPS() const;

    double getAverageProcessingTime() const;
    double getAverageLatency() const;
    double getMaxLatency() const { return maxLatency; }

    void printSummary() const;
};
