#include "Camera.h"

#include <thread>

Camera::Camera(FrameBuffer frames, double fps)
    : frames(std::move(frames)),
      fps(fps),
      interval(std::chrono::duration_cast<Clock::duration>(
          std::chrono::duration<double>(1.0 / fps)))
{
}

void Camera::start(Clock::time_point startTime, double seconds)
{
    this->startTime = startTime;
    totalFrames = static_cast<int>(seconds * fps);
    nextIndex = 0;
    delivered = 0;
    skipped = 0;
}

Frame Camera::nextFrame()
{
    if (nextIndex >= totalFrames)
        return Frame();

    // Sleep until the sensor produces the next frame. sleep_until (and not
    // sleep_for) keeps the rhythm exact: small delays do not add up.
    std::this_thread::sleep_until(startTime + interval * nextIndex);

    // If we woke up late, newer frames already replaced the one we wanted.
    // Jump to the newest one and count the ones we missed.
    int newest = static_cast<int>((Clock::now() - startTime) / interval);
    if (newest >= totalFrames)
        newest = totalFrames - 1;

    if (newest > nextIndex)
    {
        skipped += newest - nextIndex;
        nextIndex = newest;
    }

    Clock::time_point captureTime = startTime + interval * nextIndex;
    const cv::Mat& pixels = (*frames)[nextIndex % frames->size()];
    double timestampMs = nextIndex * 1000.0 / fps;

    Frame frame(pixels, nextIndex, timestampMs, captureTime);

    nextIndex++;
    delivered++;

    return frame;
}
