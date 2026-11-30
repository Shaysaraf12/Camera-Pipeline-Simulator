
#include "Pipeline.h"

#include <chrono>
#include <thread>
#include <iostream>
#include <opencv2/opencv.hpp>

Pipeline::Pipeline(const std::string& videoPath, double fps, bool displayEnabled)
    : camera(videoPath, fps),
      frameQueue(10),
      displayQueue(10),
      displayEnabled(displayEnabled)
{
}

// Producer
void Pipeline::runProducer()
{
    while (running.load())
    {
        Frame frame = camera.capture();

        if (!running.load() || frame.empty())
            break;

        if (!frameQueue.push(frame))
            break;

        std::this_thread::sleep_for(std::chrono::milliseconds(33));
    }

    frameQueue.close();
}

// Consumer
void Pipeline::runConsumer()
{
    Frame frame;
    while (frameQueue.pop(frame))
    {
        if (!running.load())
            break;

        monitor.start();
        Frame grayscale = processor.toGrayscale(frame);
        double grayTime = monitor.stop();

        monitor.start();
        Frame blurred = processor.blur(grayscale);
        double blurTime = monitor.stop();

        monitor.start();
        Frame edges = processor.detectEdges(blurred);
        double edgesTime = monitor.stop();

        double totalTime = grayTime + blurTime + edgesTime;

        monitor.recordFrame(totalTime);

        double processingFPS = 1000.0 / totalTime;

        ProcessedFrame result{
            frame, grayscale, blurred, edges
        };

        if (!displayQueue.push(result))
            {
                break;
            }
        //std::this_thread::sleep_for(std::chrono::milliseconds(50));

       // std::cout << "ID: " << frame.getId()
           //       << " | Total: " << totalTime << " ms"
             //     << " | Processing FPS: " << processingFPS
               //   << std::endl;
    }

    displayQueue.close();
}

// Display
void Pipeline::displayFrames()
{
    ProcessedFrame result;

    int displayedFrames = 0;
    auto lastTime = std::chrono::steady_clock::now();

    display.initialize();

    while (displayQueue.pop(result))
    {
        display.show(result);

        auto now = std::chrono::steady_clock::now();

        double latency = std::chrono::duration<double, std::milli>(
            now - result.original.getCaptureTime()
        ).count();

        monitor.recordLatency(latency);

        displayedFrames++;

        auto currentTime = std::chrono::steady_clock::now();

        double elapsed = std::chrono::duration<double>(
            currentTime - lastTime
        ).count();

        if (elapsed >= 1.0)
        {
            std::cout << "Actual Display FPS: "
                      << displayedFrames / elapsed << std::endl;

            displayedFrames = 0;
            lastTime = currentTime;
        }

        if (display.pollKey() == 27)
        {
            running.store(false);
            frameQueue.close();
            displayQueue.close();
            break;
        }
    }

    display.close();
}

// Main pipeline execution
void Pipeline::run()
{
    std::thread producerThread(&Pipeline::runProducer, this);
    std::thread consumerThread(&Pipeline::runConsumer, this);

    if (displayEnabled)
        displayFrames();
    else
    {
        ProcessedFrame result;
        while (displayQueue.pop(result))
        {
            double latency = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() -
                result.original.getCaptureTime()
            ).count();

            monitor.recordLatency(latency);
        }
    }

    producerThread.join();
    consumerThread.join();

    monitor.printSummary();

    std::cout << "Max Frame Queue Size: "
              << frameQueue.getMaxSize() << std::endl;

    std::cout << "Max Display Queue Size: "
              << displayQueue.getMaxSize() << std::endl;

    std::cout << "Dropped Frames: "
              << frameQueue.getDroppedFrames() << std::endl;
}
