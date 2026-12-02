#include "Pipeline.h"

#include <iostream>
#include <thread>
#include <vector>

Pipeline::Pipeline(Camera& camera, Mode mode, size_t queueCapacity,
                   FrameDisplay* display)
    : camera(camera),
      mode(mode),
      display(display),
      monitor(camera.getFPS()),
      captured(queueCapacity),
      grayDone(queueCapacity),
      blurDone(queueCapacity),
      finished(queueCapacity)
{
}

// Thread 1: takes frames from the camera at the camera's rhythm.
void Pipeline::produce()
{
    while (running.load())
    {
        Frame frame = camera.nextFrame();
        if (frame.empty())
            break;

        ProcessedFrame item;
        item.original = frame;
        captured.push(item);
    }

    captured.close();
}

// A processing thread: pop from `in`, do the work, push to `out`.
// When `in` is closed and empty, close `out` so the next thread stops too.
void Pipeline::runStage(Queue& in, Queue& out, Work work)
{
    ProcessedFrame item;

    while (in.pop(item))
    {
        Clock::time_point start = Clock::now();
        work(item);
        item.processingMs += msSince(start);

        out.push(item);
    }

    out.close();
}

// Last step, on the calling thread: statistics and (optionally) display.
void Pipeline::sink()
{
    ProcessedFrame item;

    while (finished.pop(item))
    {
        double latency = msSince(item.original.getCaptureTime());
        monitor.recordFrame(item.processingMs, latency);

        if (display)
        {
            display->show(item);

            if (display->pollKey() == 27)  // ESC
            {
                running.store(false);
                break;
            }
        }
    }
}

void Pipeline::run()
{
    Work gray  = [this](ProcessedFrame& f) { f.grayscale = processor.toGrayscale(f.original); };
    Work blur  = [this](ProcessedFrame& f) { f.blurred = processor.blur(f.grayscale); };
    Work edges = [this](ProcessedFrame& f) { f.edges = processor.detectEdges(f.blurred); };

    std::vector<std::thread> threads;
    threads.emplace_back(&Pipeline::produce, this);

    if (mode == Mode::ProducerConsumer)
    {
        Work all = [&](ProcessedFrame& f) { gray(f); blur(f); edges(f); };
        threads.emplace_back(&Pipeline::runStage, this,
                             std::ref(captured), std::ref(finished), all);
    }
    else
    {
        threads.emplace_back(&Pipeline::runStage, this,
                             std::ref(captured), std::ref(grayDone), gray);
        threads.emplace_back(&Pipeline::runStage, this,
                             std::ref(grayDone), std::ref(blurDone), blur);
        threads.emplace_back(&Pipeline::runStage, this,
                             std::ref(blurDone), std::ref(finished), edges);
    }

    monitor.beginRun(camera.getStartTime());
    sink();
    monitor.endRun();

    // After ESC the sink stopped early: close the queues so every
    // thread wakes up and finishes.
    captured.close();
    grayDone.close();
    blurDone.close();
    finished.close();

    for (auto& thread : threads)
        thread.join();
}
