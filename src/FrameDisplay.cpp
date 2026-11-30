#include "FrameDisplay.h"
#include <opencv2/opencv.hpp>

void FrameDisplay::initialize()
{
    cv::namedWindow("Original", cv::WINDOW_NORMAL);
    cv::namedWindow("Processed", cv::WINDOW_NORMAL);
    cv::namedWindow("Blurred", cv::WINDOW_NORMAL);
    cv::namedWindow("Edges", cv::WINDOW_NORMAL);

    cv::resizeWindow("Original", 480, 270);
    cv::resizeWindow("Processed", 480, 270);
    cv::resizeWindow("Blurred", 480, 270);
    cv::resizeWindow("Edges", 480, 270);

    cv::moveWindow("Original", 0, 0);
    cv::moveWindow("Processed", 490, 0);
    cv::moveWindow("Blurred", 0, 300);
    cv::moveWindow("Edges", 490, 300);
}

void FrameDisplay::show(const ProcessedFrame& frame)
{
    cv::imshow("Original", frame.original.getPixels());
    cv::imshow("Processed", frame.grayscale.getPixels());
    cv::imshow("Blurred", frame.blurred.getPixels());
    cv::imshow("Edges", frame.edges.getPixels());
}

int FrameDisplay::pollKey()
{
    return cv::waitKey(1);
}

void FrameDisplay::close()
{
    cv::destroyAllWindows();
}