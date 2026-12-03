#ifndef ANI3DS_VIDEO_WATCHDOG_H
#define ANI3DS_VIDEO_WATCHDOG_H
#include <stdint.h>
#include <math.h>

typedef struct {
    uint64_t since;
    double clock;
    unsigned presented;
    int active;
} video_watchdog_t;

/* No trigger during pause, seek, startup, audio underrun or a clock reset.
 * Actual presentation counts (not pixel changes) prevent still-scene false positives. */
static inline int video_watchdog_step(video_watchdog_t *w, uint64_t now,
                                      double clock, unsigned presented, int enabled)
{
    if (!enabled || !isfinite(clock)) { w->active = 0; return 0; }
    if (!w->active || presented != w->presented || now < w->since || clock < w->clock) {
        w->since = now; w->clock = clock; w->presented = presented; w->active = 1;
        return 0;
    }
    return now - w->since >= 5000 && clock - w->clock >= 3.0;
}
#endif
