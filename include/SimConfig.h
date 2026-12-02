#pragma once

#include <opencv2/opencv.hpp>
#include <string>

// All the knobs of one simulation run, in one place.
struct SimConfig {
    std::string videoPath = "assets/video.mp4";
    cv::Size resolution{1920, 1080};  // frames are resized to this "sensor" size
    double fps = 30.0;               // how often every camera produces a frame
    double seconds = 4.0;            // how long every camera runs
    int preloadFrames = 60;          // frames kept in memory and looped
    size_t queueCapacity = 4;        // max frames waiting between two threads
};
