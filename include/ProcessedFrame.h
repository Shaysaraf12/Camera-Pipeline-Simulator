#pragma once

#include "Frame.h"

// A frame on its way through the pipeline. Every stage fills in its part.
struct ProcessedFrame {
    Frame original;
    Frame grayscale;
    Frame blurred;
    Frame edges;

    double processingMs = 0;  // sum of the time spent in all stages
};
