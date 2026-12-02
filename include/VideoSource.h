#pragma once

#include <opencv2/opencv.hpp>
#include <memory>
#include <string>
#include <vector>

using FrameBuffer = std::shared_ptr<const std::vector<cv::Mat>>;

// Decodes a video once and keeps the frames in memory, resized to the
// "sensor" resolution. All cameras share the same buffer, so the benchmark
// measures the processing architecture and not the video decoder.
class VideoSource {
public:
    static FrameBuffer load(const std::string& path,
                            cv::Size resolution,
                            int maxFrames);
};
