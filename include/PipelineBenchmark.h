#pragma once

#include "PerformanceMonitor.h"
#include <string>

class PipelineBenchmark {
private:
    PerformanceMonitor singleThreadMonitor;
    PerformanceMonitor multiThreadMonitor;

    std::string videoPath;
    double fps;

public:
    PipelineBenchmark(const std::string& videoPath, double fps);
    void runSingleThread(bool displayEnabled = false);
    void runMultiThread(bool displayEnabled = false);
    void run(bool displayEnabled = false);
    void compareResults();
};