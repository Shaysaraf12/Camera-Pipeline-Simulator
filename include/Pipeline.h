
#pragma once

#include "Camera.h"
#include "ImageProcessor.h"
#include "PerformanceMonitor.h"
#include "FrameQueue.h"
#include "ProcessedFrame.h"
#include "FrameDisplay.h"
#include <string>

#include <atomic>

class Pipeline {
private:
    Camera camera;
    ImageProcessor processor;
    
    FrameDisplay display;
    FrameQueue<Frame> frameQueue;
    FrameQueue<ProcessedFrame> displayQueue;

    PerformanceMonitor monitor;

    std::atomic<bool> running{true};
    bool displayEnabled;

    void runProducer();
    void runConsumer();
    void displayFrames();

public:
    Pipeline(const std::string& videoPath, double fps,bool displayEnabled = true);    
    void run();
    const PerformanceMonitor& getMonitor() const {
    return monitor;
   }
};
