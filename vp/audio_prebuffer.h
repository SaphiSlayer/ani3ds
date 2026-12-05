#ifndef ANI3DS_AUDIO_PREBUFFER_H
#define ANI3DS_AUDIO_PREBUFFER_H

/* The decoder needs room for a packet before starting another audio step. */
#define AUDIO_PACKET_ROOM 3

static inline int audio_prebuffer_ready(int free_slots, int capacity, int frames_per_slot, int rate)
{
    int queued = capacity - free_slots;
    return free_slots < AUDIO_PACKET_ROOM || (double)queued * frames_per_slot / rate > 0.4;
}

#endif
