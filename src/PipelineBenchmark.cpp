#include "PipelineBenchmark.h"
#include <iostream>
#include "Pipeline.h"
#include "FrameDisplay.h"
#include <chrono>

PipelineBenchmark::PipelineBenchmark(const std::string& videoPath, double fps)
    : videoPath(videoPath), fps(fps)
{
}

void PipelineBenchmark::runMultiThread(bool displayEnabled)
{
    std::cout << "\n--- Multithreading ---\n";

    Pipeline pipeline(videoPath, fps, displayEnabled);
    pipeline.run();

    multiThreadMonitor = pipeline.getMonitor();
}

void PipelineBenchmark::runSingleThread(bool displayEnabled)
{
    std::cout << "\n--- Single Thread ---\n";

    Camera camera(videoPath, fps);
    ImageProcessor processor;
    FrameDisplay display;

    Frame frame;

    if (displayEnabled)
        display.initialize();

    while (true)
    {
        frame = camera.capture();

        if (frame.empty())
            break;

        singleThreadMonitor.start();

        Frame grayscale = processor.toGrayscale(frame);
        Frame blurred = processor.blur(grayscale);
        Frame edges = processor.detectEdges(blurred);

        double processingTime = singleThreadMonitor.stop();
        singleThreadMonitor.recordFrame(processingTime);

        double latency = std::chrono::duration<double, std::milli>(
            std::chrono::steady_clock::now() - frame.getCaptureTime()
        ).count();

        singleThreadMonitor.recordLatency(latency);

        if (displayEnabled)
        {
            ProcessedFrame result{
                frame, grayscale, blurred, edges
            };

            display.show(result);

            if (display.pollKey() == 27)
                break;
        }
    }

    if (displayEnabled)
        display.close();

    singleThreadMonitor.printSummary();
}

void PipelineBenchmark::compareResults()
{
    std::cout << "\n========== SUMMARY ==========\n";

    std::cout << "Single Thread FPS: "
              << singleThreadMonitor.getAverageFPS() << '\n';

    std::cout << "Multithreading FPS: "
              << multiThreadMonitor.getAverageFPS() << '\n';

    std::cout << "Single Thread Latency: "
              << singleThreadMonitor.getAverageLatency() << " ms\n";

    std::cout << "Multithreading Latency: "
              << multiThreadMonitor.getAverageLatency() << " ms\n";
}

void PipelineBenchmark::run(bool displayEnabled)
{
    runSingleThread(displayEnabled);
    runMultiThread(displayEnabled);
    compareResults();
}