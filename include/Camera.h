#pragma once

#include <opencv2/opencv.hpp>
#include <string>
#include "Frame.h"

class Camera {
private:
    int width;
    int height;
    double fps;
    int frameId;
    cv::VideoCapture video;

public:
    Camera(const std::string& videoPath, double fps);

    Frame capture();
    int getWidth() const;
    int getHeight() const;
    double getFPS() const;
    int getFrameId() const;

    bool isOpened() const;
};