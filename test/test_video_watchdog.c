#include <assert.h>
#include <math.h>
#include "../vp/video_watchdog.h"
int main(void) {
    video_watchdog_t w = {0};
    assert(!video_watchdog_step(&w, 0, 0, 1, 1));
    assert(!video_watchdog_step(&w, 4999, 4.9, 1, 1));
    assert(video_watchdog_step(&w, 5000, 5, 1, 1));
    assert(!video_watchdog_step(&w, 5001, 5, 2, 1));
    assert(!video_watchdog_step(&w, 12000, 5, 2, 1)); /* audio stopped */
    assert(!video_watchdog_step(&w, 13000, 7, 2, 0)); /* paused */
    assert(!video_watchdog_step(&w, 14000, 7, 2, 1));
    assert(!video_watchdog_step(&w, 20000, 1, 2, 1)); /* seek backwards */
    assert(!video_watchdog_step(&w, 26000, NAN, 2, 1));
    assert(!video_watchdog_step(&w, 30000, 2, 2, 1));
    assert(!video_watchdog_step(&w, 36000, 8, 3, 1)); /* same scene, new submitted frame */
    assert(video_watchdog_step(&w, 41000, 11, 3, 1));
    return 0;
}
