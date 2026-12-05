#include <assert.h>
#include "../vp/audio_prebuffer.h"

int main(void)
{
    /* 20 DSP ring slots, one kept empty. At 48 kHz the normal time target wins. */
    assert(!audio_prebuffer_ready(19, 0));
    assert(!audio_prebuffer_ready(10, 9.0 * 2048 / 48000));
    assert(audio_prebuffer_ready(9, 10.0 * 2048 / 48000));

    /* At 96 kHz the producer stops after the 17th buffer (363 ms). */
    assert(!audio_prebuffer_ready(3, 16.0 * 2048 / 96000));
    assert(audio_prebuffer_ready(2, 17.0 * 2048 / 96000));
    assert(audio_prebuffer_ready(0, 19.0 * 2048 / 192000));
    /* Short buffers count their actual samples, up to the producer limit. */
    assert(!audio_prebuffer_ready(3, 16.0 * 512 / 48000));
    assert(audio_prebuffer_ready(2, 17.0 * 512 / 48000));
    return 0;
}
