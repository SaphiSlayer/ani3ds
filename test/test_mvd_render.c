#include <assert.h>
#include <stddef.h>
#include "../vp/mvd_render.h"

static int polls, sleeps, reads, busy_polls, cancel_at, pixels_changed, busy_output_at;
static Result final_status;

static Result render_step(void *ctx)
{
    (void)ctx;
    return ++polls <= busy_polls ? MVD_STATUS_BUSY : final_status;
}

void svcSleepThread(int64_t ns)
{
    assert(ns > 0);
    sleeps++;
}

static int interrupted(void *ctx) { (void)ctx; return polls == cancel_at; }

static int written(void *ctx, int busy)
{
    (void)ctx;
    assert(busy == (polls <= busy_polls));
    reads++;
    return busy ? polls == busy_output_at : pixels_changed;
}

static int render(int busy, Result complete, int cancel, int changed, int early_output, Result *status)
{
    polls = sleeps = reads = 0;
    busy_polls = busy;
    final_status = complete;
    cancel_at = cancel;
    pixels_changed = changed;
    busy_output_at = early_output;
    *status = MVD_STATUS_BUSY;
    return mvd_poll_picture(NULL, interrupted, render_step, written, status);
}

int main(void)
{
    Result status;
    assert(render(2, MVD_STATUS_OK, -1, 1, -1, &status));
    assert(polls == 3 && sleeps == 2 && reads == 3 && status == MVD_STATUS_OK);
    /* Later polls could overwrite an image already written by a BUSY reply. */
    assert(render(3, MVD_STATUS_OK, -1, 0, 2, &status));
    assert(polls == 2 && sleeps == 1 && reads == 2 && status == MVD_STATUS_BUSY);
    assert(!render(0, MVD_STATUS_OK, -1, 0, -1, &status));
    assert(polls == 1 && reads == 1);
    assert(render(0, 0, -1, 1, -1, &status));
    assert(!render(0, -2, -1, 1, -1, &status));
    assert(reads == 0 && status == -2);
    assert(!render(500, MVD_STATUS_OK, 2, 1, 2, &status));
    assert(polls == 2 && reads == 1 && status == MVD_STATUS_BUSY);
    assert(!render(500, MVD_STATUS_OK, -1, 1, -1, &status));
    assert(polls == 500 && reads == 500 && status == MVD_STATUS_BUSY);
    return 0;
}
