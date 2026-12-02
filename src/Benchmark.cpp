#include "Benchmark.h"

#include "Camera.h"
#include "ImageProcessor.h"
#include "PerformanceMonitor.h"
#include "Pipeline.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <thread>

namespace {

const double kMaxDropForRealTime = 2.0;  // percent

// Every camera handled by one thread, round robin. Whatever the loop is
// too slow to pick up, the cameras skip.
void runSingleThread(std::vector<std::unique_ptr<Camera>>& cameras,
                     std::vector<PerformanceMonitor>& monitors)
{
    ImageProcessor processor;
    std::vector<bool> active(cameras.size(), true);
    size_t activeCount = cameras.size();

    for (size_t i = 0; i < cameras.size(); i++)
        monitors[i].beginRun(cameras[i]->getStartTime());

    while (activeCount > 0)
    {
        for (size_t i = 0; i < cameras.size(); i++)
        {
            if (!active[i])
                continue;

            Frame frame = cameras[i]->nextFrame();
            if (frame.empty())
            {
                active[i] = false;
                activeCount--;
                monitors[i].endRun();
                continue;
            }

            Clock::time_point start = Clock::now();
            Frame gray = processor.toGrayscale(frame);
            Frame blurred = processor.blur(gray);
            Frame edges = processor.detectEdges(blurred);
            double processingMs = msSince(start);

            monitors[i].recordFrame(processingMs,
                                    msSince(frame.getCaptureTime()));
        }
    }
}

// One Pipeline per camera, each on its own thread.
void runPipelines(std::vector<std::unique_ptr<Camera>>& cameras,
                  std::vector<PerformanceMonitor>& monitors,
                  Pipeline::Mode mode, size_t queueCapacity)
{
    std::vector<std::unique_ptr<Pipeline>> pipelines;
    for (auto& camera : cameras)
        pipelines.push_back(
            std::make_unique<Pipeline>(*camera, mode, queueCapacity));

    std::vector<std::thread> threads;
    for (auto& pipeline : pipelines)
        threads.emplace_back([&pipeline] { pipeline->run(); });

    for (auto& thread : threads)
        thread.join();

    for (size_t i = 0; i < pipelines.size(); i++)
        monitors[i] = pipelines[i]->getMonitor();
}

}  // namespace

std::string toString(Architecture arch)
{
    switch (arch)
    {
        case Architecture::SingleThread:     return "single-thread";
        case Architecture::ProducerConsumer: return "producer-consumer";
        case Architecture::StagePerThread:   return "stage-per-thread";
    }
    return "unknown";
}

Benchmark::Benchmark(const SimConfig& config)
    : config(config),
      frames(VideoSource::load(config.videoPath, config.resolution,
                               config.preloadFrames))
{
}

RunResult Benchmark::run(Architecture arch, int cameraCount)
{
    std::vector<std::unique_ptr<Camera>> cameras;
    std::vector<PerformanceMonitor> monitors(cameraCount,
                                             PerformanceMonitor(config.fps));

    // All cameras start together, a moment from now, so that thread
    // creation is not counted as lateness.
    Clock::time_point start = Clock::now() + std::chrono::milliseconds(200);
    for (int i = 0; i < cameraCount; i++)
    {
        cameras.push_back(std::make_unique<Camera>(frames, config.fps));
        cameras.back()->start(start, config.seconds);
    }

    switch (arch)
    {
        case Architecture::SingleThread:
            runSingleThread(cameras, monitors);
            break;
        case Architecture::ProducerConsumer:
            runPipelines(cameras, monitors, Pipeline::Mode::ProducerConsumer,
                         config.queueCapacity);
            break;
        case Architecture::StagePerThread:
            runPipelines(cameras, monitors, Pipeline::Mode::StagePerThread,
                         config.queueCapacity);
            break;
    }

    RunResult result;
    result.architecture = toString(arch);
    result.cameras = cameraCount;
    result.targetFps = config.fps;
    result.minFps = 1e9;

    int totalFrames = 0;
    int totalProcessed = 0;
    double worstDrop = 0;

    for (int i = 0; i < cameraCount; i++)
    {
        const PerformanceMonitor& m = monitors[i];
        int produced = cameras[i]->getTotalFrames();
        int processed = m.getFrameCount();

        // Frames that made it out, per second of camera time.
        double fps = processed / config.seconds;
        double drop = produced > 0 ? 100.0 * (produced - processed) / produced : 0;

        result.avgFps += fps / cameraCount;
        result.minFps = std::min(result.minFps, fps);
        result.avgLatencyMs += m.getAverageLatency() / cameraCount;
        result.maxLatencyMs = std::max(result.maxLatencyMs, m.getMaxLatency());
        result.avgProcessingMs += m.getAverageProcessingTime() / cameraCount;

        worstDrop = std::max(worstDrop, drop);
        totalFrames += produced;
        totalProcessed += processed;
    }

    result.dropPercent = totalFrames > 0
        ? 100.0 * (totalFrames - totalProcessed) / totalFrames : 0;
    result.realTime = worstDrop <= kMaxDropForRealTime;

    return result;
}

std::vector<RunResult> Benchmark::sweep(int maxCameras)
{
    const Architecture archs[] = {
        Architecture::SingleThread,
        Architecture::ProducerConsumer,
        Architecture::StagePerThread,
    };

    std::vector<RunResult> results;

    for (int cameras = 1; cameras <= maxCameras; cameras++)
    {
        for (Architecture arch : archs)
        {
            std::cout << "Running " << std::setw(18) << std::left
                      << toString(arch) << " with " << cameras
                      << " camera(s)..." << std::flush;

            RunResult r = run(arch, cameras);
            results.push_back(r);

            std::cout << std::fixed << std::setprecision(1)
                      << " fps " << r.avgFps
                      << ", drops " << r.dropPercent << "%"
                      << (r.realTime ? "" : "  <-- not real-time") << '\n';
        }
    }

    return results;
}

void Benchmark::printTable(const std::vector<RunResult>& results)
{
    std::cout << "\n" << std::left << std::fixed << std::setprecision(1)
              << std::setw(19) << "Architecture"
              << std::setw(9)  << "Cameras"
              << std::setw(10) << "Avg FPS"
              << std::setw(10) << "Min FPS"
              << std::setw(9)  << "Drops%"
              << std::setw(14) << "Latency ms"
              << std::setw(13) << "Max lat ms"
              << "Real-time\n"
              << std::string(92, '-') << '\n';

    for (const RunResult& r : results)
    {
        std::cout << std::setw(19) << r.architecture
                  << std::setw(9)  << r.cameras
                  << std::setw(10) << r.avgFps
                  << std::setw(10) << r.minFps
                  << std::setw(9)  << r.dropPercent
                  << std::setw(14) << r.avgLatencyMs
                  << std::setw(13) << r.maxLatencyMs
                  << (r.realTime ? "yes" : "no") << '\n';
    }

    // The headline: the most cameras each architecture kept up with.
    std::cout << "\nMax cameras in real time:\n";
    for (const std::string& name : {toString(Architecture::SingleThread),
                                    toString(Architecture::ProducerConsumer),
                                    toString(Architecture::StagePerThread)})
    {
        int best = 0;
        for (const RunResult& r : results)
            if (r.architecture == name && r.realTime)
                best = std::max(best, r.cameras);

        std::cout << "  " << std::setw(19) << name << best << '\n';
    }
}

void Benchmark::writeCsv(const std::vector<RunResult>& results,
                         const std::string& path)
{
    std::filesystem::path file(path);
    if (file.has_parent_path())
        std::filesystem::create_directories(file.parent_path());

    std::ofstream out(path);
    out << "architecture,cameras,target_fps,avg_fps,min_fps,drop_percent,"
           "avg_latency_ms,max_latency_ms,avg_processing_ms,real_time\n";

    for (const RunResult& r : results)
    {
        out << r.architecture << ',' << r.cameras << ',' << r.targetFps << ','
            << r.avgFps << ',' << r.minFps << ',' << r.dropPercent << ','
            << r.avgLatencyMs << ',' << r.maxLatencyMs << ','
            << r.avgProcessingMs << ',' << (r.realTime ? 1 : 0) << '\n';
    }

    std::cout << "\nResults saved to " << path << '\n';
}
