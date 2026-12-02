#pragma once

#include <opencv2/opencv.hpp>
#include "Timing.h"

class Frame {
private:
    cv::Mat pixels;
    int id;
    double timestamp;               // ms since the camera started
    Clock::time_point captureTime;  // when the sensor produced this frame

public:
    Frame(const cv::Mat& pixels, int id, double timestamp,
          Clock::time_point captureTime = Clock::now())
        : pixels(pixels),
          id(id),
          timestamp(timestamp),
          captureTime(captureTime)
    {
    }

    Frame()
        : id(0), timestamp(0.0)
    {
    }

    const cv::Mat& getPixels() const { return pixels; }
    int getId() const { return id; }
    double getTimestamp() const { return timestamp; }
    bool empty() const { return pixels.empty(); }
    Clock::time_point getCaptureTime() const { return captureTime; }
};
