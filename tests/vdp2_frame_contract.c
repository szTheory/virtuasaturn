#include "virtuasaturn/core.h"

#include <stdio.h>

int main(void)
{
    vs_video_capability_info video = {0};
    const vs_status status = vs_video_capability(VS_PROFILE_DIRECT_LOAD, &video);
    const int passed = status == VS_OK && video.available == 1U;

    (void)puts("TAP version 13");
    (void)puts("1..1");
    (void)puts(passed ? "ok 1 - profile-3 video capability is available" :
                        "not ok 1 - profile-3 video capability is available");
    return passed ? 0 : 1;
}
