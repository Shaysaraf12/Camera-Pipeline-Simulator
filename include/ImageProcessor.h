#pragma once

#include "Frame.h"

class ImageProcessor {
public:
    Frame toGrayscale(const Frame& frame);
    Frame detectEdges(const Frame& frame);
    Frame blur(const Frame& frame);
};