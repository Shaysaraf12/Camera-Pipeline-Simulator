#pragma once

#include "SimConfig.h"
#include "VideoSource.h"

#include <string>
#include <vector>

enum class Architecture { SingleThread, ProducerConsumer, StagePerThread };

std::string toString(Architecture arch);

// The result of running N cameras with one architecture.
struct RunResult {
    std::string architecture;
    int cameras = 0;
    double targetFps = 0;
    double avgFps = 0;          // average over cameras
    double minFps = 0;          // the worst camera
    double dropPercent = 0;     // frames the sensors produced but never got out
    double avgLatencyMs = 0;
    double maxLatencyMs = 0;
    double avgProcessingMs = 0;
    bool realTime = false;      // every camera lost at most 2% of its frames
};

// Answers the project's question: how many cameras can each architecture
// handle in real time?
class Benchmark {
public:
    explicit Benchmark(const SimConfig& config);

    RunResult run(Architecture arch, int cameras);
    std::vector<RunResult> sweep(int maxCameras);

    static void printTable(const std::vector<RunResult>& results);
    static void writeCsv(const std::vector<RunResult>& results,
                         const std::string& path);

private:
    SimConfig config;
    FrameBuffer frames;
};
