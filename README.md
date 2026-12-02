# Camera Pipeline Simulator

**How many cameras can one computer process in real time, and which threading architecture gets the furthest?**

Real systems such as cars, drones and security systems take frames from several cameras at a fixed rate. Every frame has to be processed before the next one arrives. When the system falls behind, frames are lost. This project simulates that situation in C++ and OpenCV and measures three architectures against each other.

## Result

1080p frames at 30 fps per camera, processed with grayscale, Gaussian blur and Canny edge detection, on a laptop CPU (Intel i5-1335U, 12 threads, WSL2):

![Benchmark results](results/benchmark.png)

| Architecture | Max cameras in real time* | FPS per camera at 12 cameras | Avg latency at 8 cameras |
|---|---|---|---|
| Single thread | **1** | 3.8 | 42 ms |
| Producer / consumer | **8** | 24.2 | 57 ms |
| Stage per thread | **7** | 23.1 | 57 ms |

\* *Real time means every camera lost at most 2% of its frames.*

### What the numbers show

- **A single thread can handle only one camera.** Processing one 1080p frame takes about 24 ms, out of a budget of 33 ms per frame. Two cameras need 48 ms of work every 33 ms. Each extra camera only divides the same thread's time further: with 12 cameras, each one gets 3.8 fps.
- **Producer/consumer scales with the CPU cores.** Each camera gets its own processing thread, so the operating system spreads the cameras over the cores. The limit appears at about 8 cameras: under that load the time per frame grows from 24 to 33 ms. Shared cache and memory bandwidth, slower efficiency cores and lower turbo clocks all contribute, until a frame no longer fits in its 33 ms budget.
- **Splitting the work into stages did not help here.** A thread per stage creates 5 threads per camera instead of 3, and adds handoffs through queues. The total work is the same, so once the cores are full the extra threads only add overhead.
- **A stage pipeline is limited by its slowest stage.** At 4K a single camera cannot reach 30 fps with any architecture. A frame takes about 77 ms, and one stage alone takes more than 33 ms, so even the stage pipeline peaks at about 16 fps.
- **Queues trade frame loss for latency.** When processing falls behind, the multi-threaded pipelines keep up to 4 frames waiting in each queue, so latency rises to 125-185 ms once they are overloaded. The single thread does not keep old frames: it always takes the newest frame from the sensor, so its latency stays lower but it loses more frames.

The numbers vary by a few percent between runs, especially on a laptop under WSL. Run the benchmark on your own machine to get your numbers.

## Architectures

```
Single thread       one loop:  camera 1 -> process -> camera 2 -> process -> ...

Producer/consumer   per camera:  camera --[queue]--> gray+blur+edges --[queue]--> sink

Stage per thread    per camera:  camera --[queue]--> gray --[queue]--> blur
                                        --[queue]--> edges --[queue]--> sink
```

Each `--[queue]-->` connects two different threads. The queues are bounded and **drop the oldest frame** when full. A real-time system prefers a fresh frame over an old one.

## How the simulation works

- **`Camera` behaves like a sensor.** A new frame becomes available every 1/fps seconds, whether or not anyone is ready to take it. If the reader is late, the frames it missed are counted as skipped. The camera uses `sleep_until` rather than `sleep_for`, so small delays do not accumulate.
- **Frames are decoded once and kept in memory** (`VideoSource`), resized to the chosen resolution. The benchmark measures the processing architecture, not the video decoder.
- **OpenCV's internal thread pool is disabled** (`cv::setNumThreads(1)`), so the only parallelism comes from the architecture under test.
- **Latency** is measured from the moment the sensor produced the frame until it leaves the pipeline.
- **FPS** counts frames that made it all the way through, divided by the run time. It is not `1000 / processing time`.

## Build and run

Requirements: a C++17 compiler, CMake and OpenCV 4.

```bash
cmake -S . -B build
cmake --build build -j

# How many cameras can each architecture handle? (about 3 minutes)
./build/simulator bench

# One camera with live video windows (ESC to quit)
./build/simulator demo --arch stage-per-thread --res 1280x720

# Graph from results/results.csv (needs: pip install matplotlib)
python3 tools/plot_results.py
```

Useful options: `--res 1280x720`, `--fps 60`, `--max-cameras 16`, `--seconds 10`, `--queue 2`, `--video PATH`. Run `./build/simulator` with no arguments for the full list.

## Project structure

| File | Role |
|---|---|
| `Camera` | Simulated sensor: fixed frame rate, skips frames when the reader is late |
| `VideoSource` | Loads and resizes the video once; all cameras share the frames |
| `FrameQueue` | Bounded thread-safe queue (mutex + condition variable, drop-oldest) |
| `ImageProcessor` | The three filters: grayscale, blur, Canny |
| `Pipeline` | Multi-threaded pipeline for one camera (producer/consumer or stage per thread) |
| `PerformanceMonitor` | FPS, processing time, latency and missed deadlines for one camera |
| `Benchmark` | Runs every architecture with 1..N cameras, prints the table, writes CSV |
| `tools/plot_results.py` | Draws `results/benchmark.png` from the CSV |

## Ideas for next steps

- **Per-stage timing:** show which filter is the bottleneck.
- **Thread pool:** a fixed number of workers shared by all cameras, instead of threads per camera.
- **Blocking queue:** a backpressure policy to compare with drop-oldest.
- **Lock-free ring buffer** in place of the mutex-based queue.
