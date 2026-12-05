#ifndef ANI3DS_PLAYBACK_SYNC_H
#define ANI3DS_PLAYBACK_SYNC_H

#include <math.h>

/* Hold the audio clock while the video decoder catches up. A future frame
 * already waiting in the ring means the current picture is due to stay up. */
static inline int playback_hold_audio(int holding, double clock, double shown,
                                      double next, int video_ended, double frame_interval)
{
    if (video_ended || !isfinite(shown) || next > clock + 0.02) return 0;
    double threshold = holding ? 0.10 : 0.35;
    return clock - shown > fmax(threshold, 2 * frame_interval);
}

#endif
