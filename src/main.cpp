
#include "Pipeline.h"

int main()
{
    Pipeline pipeline("assets/video.mp4", 30);

    pipeline.run();

    return 0;
}
