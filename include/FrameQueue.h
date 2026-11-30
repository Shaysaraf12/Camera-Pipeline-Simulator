
#pragma once

#include <queue>
#include <mutex>
#include <condition_variable>
#include <algorithm>

template <typename T>
class FrameQueue {
private:
    std::queue<T> frames;
    std::mutex mtx;
    std::condition_variable cvNotEmpty;
   // std::condition_variable cvNotFull;
    size_t capacity;
    size_t maxQueueSize = 0;
    size_t droppedFrames = 0;
    bool closed = false;

public:
   FrameQueue(size_t capacity = 10)
    : capacity(capacity) {}

    bool push(const T& frame)
    {
        std::unique_lock<std::mutex> lock(mtx);

        if (closed)
        return false;

        if (frames.size() >= capacity)
        {
            frames.pop();
            droppedFrames++;

        }

        frames.push(frame);
        maxQueueSize = std::max(maxQueueSize, frames.size());
        cvNotEmpty.notify_one();

        return true;
    }

    bool pop(T& frame)
    {
        std::unique_lock<std::mutex> lock(mtx);

        cvNotEmpty.wait(lock, [this] {
            return !frames.empty() || closed;
        });

        if (frames.empty())
            return false;

        frame = frames.front();
        frames.pop();

        //cvNotFull.notify_one();

        return true;
    }
    size_t getMaxSize()
    {
        std::lock_guard<std::mutex> lock(mtx);
        return maxQueueSize;   
    }

    void close()
    {
        {
            std::lock_guard<std::mutex> lock(mtx);
            closed = true;
        }

        cvNotEmpty.notify_all();
       // cvNotFull.notify_all();
    }

    size_t size()
    {
        std::lock_guard<std::mutex> lock(mtx);
        return frames.size();
    }

    size_t getDroppedFrames()
  {
    std::lock_guard<std::mutex> lock(mtx);
    return droppedFrames;
  }
};
