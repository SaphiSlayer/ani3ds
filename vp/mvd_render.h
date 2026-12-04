#ifndef ANI3DS_MVD_RENDER_H
#define ANI3DS_MVD_RENDER_H

#include <3ds.h>

/* In nonblocking mode libctru requires another render call while busy.
 * The decoder can already have touched the pixels during that interval. */
static inline int mvd_poll_picture(MVDSTD_Config *cfg, void *ctx,
                                   int (*interrupted)(void *), int (*written)(void *),
                                   Result *status)
{
    for (int poll = 0; poll < 500 && !interrupted(ctx); poll++) {
        *status = mvdstdRenderVideoFrame(cfg, false);
        if (*status != MVD_STATUS_BUSY)
            return (*status == MVD_STATUS_OK || *status == 0) && written(ctx);
        svcSleepThread(200000);
    }
    return 0;
}

#endif
