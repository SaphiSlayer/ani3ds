#include <assert.h>
#include "../vp/audio_prebuffer.h"

int main(void)
{
    /* 20 DSP ring slots, one kept empty. At 48 kHz the normal time target wins. */
    assert(!audio_prebuffer_ready(19, 19, 2048, 48000));
    assert(!audio_prebuffer_ready(10, 19, 2048, 48000));
    assert(audio_prebuffer_ready(9, 19, 2048, 48000));

    /* At 96 kHz the producer stops after the 17th buffer (363 ms). */
    assert(!audio_prebuffer_ready(3, 19, 2048, 96000));
    assert(audio_prebuffer_ready(2, 19, 2048, 96000));
    assert(audio_prebuffer_ready(0, 19, 2048, 192000));
    return 0;
}
