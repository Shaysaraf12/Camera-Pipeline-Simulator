#pragma once

#include "Frame.h"
#include "VideoSource.h"
#include "Timing.h"

// Simulates a real camera sensor: a new frame appears every 1/fps seconds,
// whether or not anyone is ready to take it. If the caller is late, the
// frames it missed are gone (counted as skipped), just like a real sensor.
class Camera {
private:
    FrameBuffer frames;
    double fps;
    Clock::duration interval;

    Clock::time_point startTime;
    int totalFrames = 0;  // frames the sensor produces during the run
    int nextIndex = 0;    // index of the next frame we have not handed out
    int delivered = 0;
    int skipped = 0;

public:
    Camera(FrameBuffer frames, double fps);

    // Starts the sensor clock. The camera produces frames for `seconds`.
    void start(Clock::time_point startTime, double seconds);

    // Waits until the next frame is due and returns it.
    // Returns an empty Frame when the run is over.
    Frame nextFrame();

    double getFPS() const { return fps; }
    Clock::time_point getStartTime() const { return startTime; }
    int getTotalFrames() const { return totalFrames; }
    int getDeliveredFrames() const { return delivered; }
    int getSkippedFrames() const { return skipped; }
};
