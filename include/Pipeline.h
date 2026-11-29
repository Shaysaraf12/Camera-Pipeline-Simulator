
#pragma once

#include "Camera.h"
#include "ImageProcessor.h"
#include "PerformanceMonitor.h"
#include "FrameQueue.h"
#include "ProcessedFrame.h"
#include <string>

#include <atomic>

class Pipeline {
private:
    Camera camera;
    ImageProcessor processor;

    FrameQueue<Frame> frameQueue;
    FrameQueue<ProcessedFrame> displayQueue;

    PerformanceMonitor monitor;

    std::atomic<bool> running{true};

    void runProducer();
    void runConsumer();
    void displayFrames();

public:
    Pipeline(const std::string& videoPath, double fps);
    void run();
};
