#include "Camera.h"
#include "Frame.h"

using namespace std;

Camera::Camera(const string& videoPath, double fps)
    : width(0), height(0), fps(fps), frameId(0)
{
    video.open(videoPath);

    if (video.isOpened()) {
        width = video.get(cv::CAP_PROP_FRAME_WIDTH);
        height = video.get(cv::CAP_PROP_FRAME_HEIGHT);
    }
}

Frame Camera::capture()
{
    cv::Mat pixels;

    if (!video.read(pixels))
        return Frame(pixels, -1, 0.0);

    double timestamp = frameId * (1000.0 / fps);

    return Frame(pixels, frameId++, timestamp);
}

int Camera::getWidth() const {
    return width;
}

int Camera::getHeight() const {
    return height;
}

double Camera::getFPS() const {
    return fps;
}

int Camera::getFrameId() const {
    return frameId;
}

bool Camera::isOpened() const {
    return video.isOpened();
}