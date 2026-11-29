#pragma once

#include "Frame.h"

struct ProcessedFrame {
    Frame original;
    Frame grayscale;
    Frame blurred;
    Frame edges;
};