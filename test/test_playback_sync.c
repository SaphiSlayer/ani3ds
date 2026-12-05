#include <assert.h>
#include "../vp/playback_sync.h"

int main(void)
{
    const double interval = 1.0 / 24;
    assert(!playback_hold_audio(0, 1, 0.96, NAN, 0, interval));
    assert(playback_hold_audio(0, 2, 1.61, 1.66, 0, interval));
    assert(playback_hold_audio(0, 2, 1.5, NAN, 0, interval));
    assert(playback_hold_audio(1, 2, 1.85, 1.9, 0, interval));
    assert(!playback_hold_audio(1, 2, 1.94, NAN, 0, interval));
    assert(!playback_hold_audio(1, 2, 1, 2.5, 0, interval));
    assert(!playback_hold_audio(1, 2, 1, NAN, 1, interval));
    assert(!playback_hold_audio(0, 2, NAN, NAN, 0, interval));
    assert(!playback_hold_audio(0, 2, 1.5, NAN, 0, 0.4));
    return 0;
}
