#pragma once

#include "ProcessedFrame.h"

class FrameDisplay {
public:
    void initialize();
    void show(const ProcessedFrame& frame);
    int pollKey();
    void close();
};

