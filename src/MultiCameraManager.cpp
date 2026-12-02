
#include "MultiCameraManager.h"

#include "Pipeline.h"
#include "Camera.h"
#include "ImageProcessor.h"
#include "PerformanceMonitor.h"

#include <iostream>
#include <thread>
#include <vector>
#include <memory>
#include <chrono>

MultiCameraManager::MultiCameraManager(
    const std::vector<std::string>& videoPaths,
    double fps)
    : videoPaths(videoPaths), fps(fps)
{
}

// Single Thread
void MultiCameraManager::runSingleThread()
{
    std::cout << "\n========== MULTI CAMERA - SINGLE THREAD ==========\n";

    std::vector<std::unique_ptr<Camera>> cameras;
    std::vector<std::unique_ptr<ImageProcessor>> processors;
    std::vector<std::unique_ptr<PerformanceMonitor>> monitors;

    std::vector<bool> active(videoPaths.size(), true);
    const auto frameInterval = std::chrono::duration<double>(1.0 / fps);

    std::vector<std::chrono::steady_clock::time_point> nextFrameTime(
        videoPaths.size(),
        std::chrono::steady_clock::now()
    );

    for (const auto& path : videoPaths)
    {
        cameras.push_back(std::make_unique<Camera>(path, fps));
        processors.push_back(std::make_unique<ImageProcessor>());
        monitors.push_back(std::make_unique<PerformanceMonitor>());
    }

    size_t activeCameras = videoPaths.size();

    while (activeCameras > 0)
    {
        for (size_t i = 0; i < cameras.size(); i++)
        {
            if (!active[i])
                continue;
            std::this_thread::sleep_until(nextFrameTime[i]);

            Frame frame = cameras[i]->capture();

            if (frame.empty())
            {
                active[i] = false;
                activeCameras--;
                continue;
            }

            monitors[i]->start();

            Frame grayscale = processors[i]->toGrayscale(frame);
            Frame blurred = processors[i]->blur(grayscale);
            Frame edges = processors[i]->detectEdges(blurred);

            double processingTime = monitors[i]->stop();

            monitors[i]->recordFrame(processingTime);

            double latency = std::chrono::duration<double, std::milli>(
                std::chrono::steady_clock::now() - frame.getCaptureTime()
            ).count();

            monitors[i]->recordLatency(latency);
            nextFrameTime[i] += std::chrono::duration_cast<
                std::chrono::steady_clock::duration
            >(frameInterval);
        }
    }

    for (size_t i = 0; i < monitors.size(); i++)
    {
        std::cout << "\n--- Camera " << i + 1 << " ---\n";
        monitors[i]->printSummary();
    }
}

// Multithreading
void MultiCameraManager::runMultiThread()
{
    std::cout << "\n========== MULTI CAMERA - MULTITHREADING ==========\n";

    std::vector<std::thread> threads;

    for (size_t i = 0; i < videoPaths.size(); i++)
    {
        std::cout << "Starting Camera " << i + 1 << std::endl;

        threads.emplace_back([this, i]()
        {
            Pipeline pipeline(videoPaths[i], fps, false);
            pipeline.run();
        });
    }

    for (auto& thread : threads)
    {
        thread.join();
    }

    std::cout << "\nAll cameras finished.\n";
}

// Mode selection
void MultiCameraManager::run(bool useMultithreading)
{
    if (useMultithreading)
        runMultiThread();
    else
        runSingleThread();
}
