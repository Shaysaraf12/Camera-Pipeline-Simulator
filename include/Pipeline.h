#pragma once

#include "Camera.h"
#include "FrameDisplay.h"
#include "FrameQueue.h"
#include "ImageProcessor.h"
#include "PerformanceMonitor.h"
#include "ProcessedFrame.h"

#include <atomic>
#include <functional>

// A multi-threaded pipeline for ONE camera.
//
// ProducerConsumer:  camera -> [queue] -> gray+blur+edges -> [queue] -> sink
// StagePerThread:    camera -> [queue] -> gray -> [queue] -> blur
//                           -> [queue] -> edges -> [queue] -> sink
//
// Every arrow into a [queue] is a different thread. The sink runs on the
// thread that called run(): it records statistics and shows the windows.
class Pipeline {
public:
    enum class Mode { ProducerConsumer, StagePerThread };

    Pipeline(Camera& camera, Mode mode, size_t queueCapacity,
             FrameDisplay* display = nullptr);

    // Runs until the camera stops producing frames (or ESC is pressed).
    void run();

    const PerformanceMonitor& getMonitor() const { return monitor; }

private:
    using Queue = FrameQueue<ProcessedFrame>;
    using Work = std::function<void(ProcessedFrame&)>;

    Camera& camera;
    Mode mode;
    FrameDisplay* display;
    ImageProcessor processor;
    PerformanceMonitor monitor;
    std::atomic<bool> running{true};

    Queue captured;    // camera -> first stage
    Queue grayDone;    // gray   -> blur   (StagePerThread only)
    Queue blurDone;    // blur   -> edges  (StagePerThread only)
    Queue finished;    // last stage -> sink

    void produce();
    void runStage(Queue& in, Queue& out, Work work);
    void sink();
};
