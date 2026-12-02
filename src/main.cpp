#include "Benchmark.h"
#include "Camera.h"
#include "FrameDisplay.h"
#include "Pipeline.h"
#include "SimConfig.h"
#include "VideoSource.h"

#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void printUsage()
{
    std::cout <<
        "Camera Pipeline Simulator\n"
        "\n"
        "Usage:\n"
        "  simulator demo  [options]   one camera, with video windows (ESC to quit)\n"
        "  simulator bench [options]   how many cameras can each architecture handle?\n"
        "\n"
        "Options:\n"
        "  --video PATH        video file            (default assets/video.mp4)\n"
        "  --res WxH           sensor resolution     (default 1920x1080)\n"
        "  --fps N             camera frame rate     (default 30)\n"
        "  --seconds N         run time per test     (default 4, demo: 30)\n"
        "  --queue N           queue capacity        (default 4)\n"
        "  --preload N         frames kept in memory (default 60)\n"
        "  --arch NAME         demo only: producer-consumer | stage-per-thread\n"
        "  --max-cameras N     bench only            (default 12)\n"
        "  --csv PATH          bench only            (default results/results.csv)\n";
}

cv::Size parseResolution(const std::string& text)
{
    size_t x = text.find('x');
    if (x == std::string::npos)
        throw std::invalid_argument("Resolution must look like 1280x720");

    return cv::Size(std::stoi(text.substr(0, x)), std::stoi(text.substr(x + 1)));
}

int runDemo(const SimConfig& config, Pipeline::Mode mode)
{
    std::cout << "Loading video...\n";
    FrameBuffer frames = VideoSource::load(config.videoPath, config.resolution,
                                           config.preloadFrames);

    // Open the windows first: it takes a moment, and the camera
    // should not start producing frames before anyone can take them.
    FrameDisplay display;
    display.initialize();

    Camera camera(frames, config.fps);
    camera.start(Clock::now(), config.seconds);

    Pipeline pipeline(camera, mode, config.queueCapacity, &display);
    pipeline.run();

    display.close();

    pipeline.getMonitor().printSummary();
    std::cout << "Frames skipped by the camera: " << camera.getSkippedFrames()
              << " of " << camera.getTotalFrames() << '\n';
    return 0;
}

int runBench(const SimConfig& config, int maxCameras, const std::string& csvPath)
{
    std::cout << "Loading video (" << config.resolution.width << 'x'
              << config.resolution.height << ")...\n";

    Benchmark benchmark(config);
    auto results = benchmark.sweep(maxCameras);

    Benchmark::printTable(results);
    Benchmark::writeCsv(results, csvPath);
    return 0;
}

}  // namespace

int main(int argc, char** argv)
{
    if (argc < 2)
    {
        printUsage();
        return 1;
    }

    std::string command = argv[1];
    SimConfig config;
    Pipeline::Mode mode = Pipeline::Mode::ProducerConsumer;
    int maxCameras = 12;
    std::string csvPath = "results/results.csv";
    bool secondsGiven = false;

    // OpenCV uses its own thread pool inside filters like GaussianBlur.
    // Turn it off, so the only parallelism is the one our architectures create.
    cv::setNumThreads(1);

    try
    {
        for (int i = 2; i < argc; i++)
        {
            std::string option = argv[i];
            if (i + 1 >= argc)
                throw std::invalid_argument("Missing value for " + option);
            std::string value = argv[++i];

            if (option == "--video")            config.videoPath = value;
            else if (option == "--res")         config.resolution = parseResolution(value);
            else if (option == "--fps")         config.fps = std::stod(value);
            else if (option == "--seconds")   { config.seconds = std::stod(value); secondsGiven = true; }
            else if (option == "--queue")       config.queueCapacity = std::stoul(value);
            else if (option == "--preload")     config.preloadFrames = std::stoi(value);
            else if (option == "--max-cameras") maxCameras = std::stoi(value);
            else if (option == "--csv")         csvPath = value;
            else if (option == "--arch")
            {
                if (value == "producer-consumer")     mode = Pipeline::Mode::ProducerConsumer;
                else if (value == "stage-per-thread") mode = Pipeline::Mode::StagePerThread;
                else throw std::invalid_argument("Unknown architecture: " + value);
            }
            else
                throw std::invalid_argument("Unknown option: " + option);
        }

        if (command == "demo")
        {
            if (!secondsGiven)
                config.seconds = 30;
            return runDemo(config, mode);
        }

        if (command == "bench")
            return runBench(config, maxCameras, csvPath);

        printUsage();
        return 1;
    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
