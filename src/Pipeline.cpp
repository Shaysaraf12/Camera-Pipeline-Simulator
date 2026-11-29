
#include "Pipeline.h"

#include <chrono>
#include <thread>
#include <iostream>
#include <opencv2/opencv.hpp>

Pipeline::Pipeline(const std::string& videoPath, double fps)
    : camera(videoPath, fps)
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
            break;

        std::cout << "ID: " << frame.getId()
                  << " | Total: " << totalTime << " ms"
                  << " | Processing FPS: " << processingFPS
                  << std::endl;
    }

    displayQueue.close();
}

// Display
void Pipeline::displayFrames()
{
    ProcessedFrame result;
    int displayedFrames = 0;
    auto lastTime = std::chrono::steady_clock::now();

    cv::namedWindow("Original", cv::WINDOW_NORMAL);
    cv::namedWindow("Processed", cv::WINDOW_NORMAL);
    cv::namedWindow("Blurred", cv::WINDOW_NORMAL);
    cv::namedWindow("Edges", cv::WINDOW_NORMAL);

    cv::resizeWindow("Original", 480, 270);
    cv::resizeWindow("Processed", 480, 270);
    cv::resizeWindow("Blurred", 480, 270);
    cv::resizeWindow("Edges", 480, 270);

    cv::moveWindow("Original", 0, 0);
    cv::moveWindow("Processed", 490, 0);
    cv::moveWindow("Blurred", 0, 300);
    cv::moveWindow("Edges", 490, 300);

    while (displayQueue.pop(result))
    {
        cv::imshow("Original", result.original.getPixels());
        cv::imshow("Processed", result.grayscale.getPixels());
        cv::imshow("Blurred", result.blurred.getPixels());
        cv::imshow("Edges", result.edges.getPixels());

        auto now = std::chrono::steady_clock::now();

        double latency = std::chrono::duration<double, std::milli>(
        now - result.original.getCaptureTime()
        ).count();
        
        monitor.recordLatency(latency);

        std::cout << "Frame ID: " << result.original.getId()
          << " | Latency: " << latency << " ms" << std::endl;

        std::cout << "Frame Queue: " << frameQueue.size()
          << " | Display Queue: " << displayQueue.size()
          << std::endl;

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

        if (cv::waitKey(1) == 27)
        {
            running.store(false);

            frameQueue.close();
            displayQueue.close();

            break;
        }
    }

    cv::destroyAllWindows();
}

// Main pipeline execution
void Pipeline::run()
{
    std::thread producerThread(&Pipeline::runProducer, this);
    std::thread consumerThread(&Pipeline::runConsumer, this);

    displayFrames();

    producerThread.join();
    consumerThread.join();

    monitor.printSummary();
    std::cout << "Max Frame Queue Size: "
          << frameQueue.getMaxSize() << std::endl;

    std::cout << "Max Display Queue Size: "
          << displayQueue.getMaxSize() << std::endl;
}
