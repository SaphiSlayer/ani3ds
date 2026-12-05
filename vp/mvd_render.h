#ifndef ANI3DS_MVD_RENDER_H
#define ANI3DS_MVD_RENDER_H

#include <3ds.h>

/* A render call can deliver a picture while returning BUSY. Calling it
 * again with the same destination can consume and overwrite that picture. */
static inline int mvd_poll_picture(void *ctx, int (*interrupted)(void *),
                                   Result (*render)(void *), int (*written)(void *, int),
                                   Result *status)
{
    for (int poll = 0; poll < 500 && !interrupted(ctx); poll++) {
        *status = render(ctx);
        if (interrupted(ctx)) return 0;
        if (*status != MVD_STATUS_BUSY)
            return (*status == MVD_STATUS_OK || *status == 0) && written(ctx, 0);
        if (written(ctx, 1)) return 1;
        svcSleepThread(200000);
    }
    return 0;
}

#endif
