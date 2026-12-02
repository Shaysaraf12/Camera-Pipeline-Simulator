cmake_minimum_required(VERSION 3.16)
project(CameraPipelineSimulator CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(OpenCV REQUIRED)
find_package(Threads REQUIRED)

add_executable(simulator
    src/main.cpp
    src/Benchmark.cpp
    src/Camera.cpp
    src/FrameDisplay.cpp
    src/ImageProcessor.cpp
    src/PerformanceMonitor.cpp
    src/Pipeline.cpp
    src/VideoSource.cpp
)

target_include_directories(simulator PRIVATE include ${OpenCV_INCLUDE_DIRS})
target_link_libraries(simulator PRIVATE ${OpenCV_LIBS} Threads::Threads)
target_compile_options(simulator PRIVATE -Wall -Wextra)
