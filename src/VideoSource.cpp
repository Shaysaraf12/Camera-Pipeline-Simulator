#include "VideoSource.h"

#include <stdexcept>

FrameBuffer VideoSource::load(const std::string& path,
                              cv::Size resolution,
                              int maxFrames)
{
    cv::VideoCapture video(path);

    if (!video.isOpened())
        throw std::runtime_error("Cannot open video: " + path);

    auto frames = std::make_shared<std::vector<cv::Mat>>();
    cv::Mat raw;

    while (static_cast<int>(frames->size()) < maxFrames && video.read(raw))
    {
        cv::Mat resized;
        cv::resize(raw, resized, resolution, 0, 0, cv::INTER_AREA);
        frames->push_back(resized);
    }

    if (frames->empty())
        throw std::runtime_error("Video has no frames: " + path);

    return frames;
}
