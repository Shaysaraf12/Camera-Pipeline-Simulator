#pragma once
#include <chrono>
#include <opencv2/opencv.hpp>


class Frame {
private:
    cv::Mat pixels;
    int id;
    double timestamp;
    std::chrono::steady_clock::time_point captureTime;

public:
    Frame(const cv::Mat& pixels, int id, double timestamp)
    : pixels(pixels),
      id(id),
      timestamp(timestamp),
      captureTime(std::chrono::steady_clock::now())
    {
    }

    Frame()
        : id(0), timestamp(0.0)
    {

    }
    const cv::Mat& getPixels() const {
        return pixels;
    }

    int getId() const {
        return id;
    }

    double getTimestamp() const {
        return timestamp;
    }

    bool empty() const {
        return pixels.empty();
    }

    std::chrono::steady_clock::time_point getCaptureTime() const {
    return captureTime;
    }
};