#pragma once

#include <string>
#include <vector>

class MultiCameraManager {
private:
    std::vector<std::string> videoPaths;
    double fps;

public:
    MultiCameraManager(const std::vector<std::string>& videoPaths,
                       double fps);

    void runSingleThread();
    void runMultiThread();
    void run(bool useMultithreading);
};