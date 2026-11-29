#include "ImageProcessor.h"

Frame ImageProcessor::toGrayscale(const Frame& frame)
{
    cv::Mat gray;

    cv::cvtColor(frame.getPixels(), gray, cv::COLOR_BGR2GRAY);

    return Frame(gray, frame.getId(), frame.getTimestamp());
}

Frame ImageProcessor::detectEdges(const Frame& frame)
{
    cv::Mat edges;

    cv::Canny(frame.getPixels(), edges, 50, 150);

    return Frame(edges, frame.getId(), frame.getTimestamp());
}

Frame ImageProcessor::blur(const Frame& frame)
{
    cv::Mat blurred;

    cv::GaussianBlur(frame.getPixels(), blurred, cv::Size(5, 5), 0);

    return Frame(blurred, frame.getId(), frame.getTimestamp());
}