
#include "PipelineBenchmark.h"
#include "Pipeline.h"
#include "MultiCameraManager.h"

#include <iostream>
#include <vector>
#include <string>

int main()
{
    const std::string videoPath = "assets/video.mp4";
    const double fps = 30.0;

    int choice;

    while (true)
    {
        std::cout << "\n========== CAMERA PIPELINE SIMULATOR ==========\n";
        std::cout << "1. Single Thread\n";
        std::cout << "2. Multithreading\n";
        std::cout << "3. Benchmark (Compare Both)\n";
        std::cout << "4. Multi Camera\n";
        std::cout << "5. Exit\n";
        std::cout << "Choose an option: ";

        std::cin >> choice;

        if (choice == 5)
            break;

        if (choice == 3)
        {
            int displayChoice;

            std::cout << "\nDisplay video windows?\n";
            std::cout << "1. Yes\n";
            std::cout << "2. No\n";
            std::cout << "Choose an option: ";

            std::cin >> displayChoice;

            if (displayChoice != 1 && displayChoice != 2)
            {
                std::cout << "Invalid display option.\n";
                continue;
            }

            PipelineBenchmark benchmark(videoPath, fps);
            benchmark.run(displayChoice == 1);

            continue;
        }

        if (choice == 1 || choice == 2)
        {
            int displayChoice;

            std::cout << "\nDisplay video windows?\n";
            std::cout << "1. Yes\n";
            std::cout << "2. No\n";
            std::cout << "Choose an option: ";

            std::cin >> displayChoice;

            if (displayChoice != 1 && displayChoice != 2)
            {
                std::cout << "Invalid display option.\n";
                continue;
            }

            if (choice == 1)
            {
                PipelineBenchmark benchmark(videoPath, fps);
                benchmark.runSingleThread(displayChoice == 1);
            }
            else
            {
                Pipeline pipeline(videoPath, fps, displayChoice == 1);
                pipeline.run();
            }
        }
        else if (choice == 4)
        {
            std::vector<std::string> videoPaths = {
                "assets/video.mp4",
                "assets/video2.mp4"
            };

            int mode;

            std::cout << "\n========== MULTI CAMERA ==========\n";
            std::cout << "1. Single Thread\n";
            std::cout << "2. Multithreading\n";
            std::cout << "Choose mode: ";

            std::cin >> mode;

            if (mode != 1 && mode != 2)
            {
                std::cout << "Invalid mode.\n";
                continue;
            }

            MultiCameraManager manager(videoPaths, fps);
            manager.run(mode == 2);
        }
        else
        {
            std::cout << "Invalid option. Try again.\n";
        }
    }

    return 0;
}
