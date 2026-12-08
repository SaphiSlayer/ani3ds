#ifndef PLAYUI_H
#define PLAYUI_H
/* The bottom screen while a video plays: drawn by the CPU straight into the bottom framebuffer
 * (the GPU and its memory belong to the video), with touch buttons for the player.
 * Text is UTF-8 (Latin-1 + a few typographic characters; anything else shows as '?'). */

/* what a touch asked for (playui_input) */
enum {
    PU_NONE, PU_PAUSE, PU_BACK, PU_FWD, PU_NEXT, PU_STOP,
    PU_SUBS, PU_SUB_MINUS, PU_SUB_PLUS, PU_VOL_MINUS, PU_VOL_PLUS,
    PU_WIDE, PU_SCREEN, PU_GOTO, PU_SEEK
};

typedef struct {
    double pos, dur, buffered;   /* seconds; buffered = how far ahead of pos is loaded */
    double seek_to;              /* L/R presses being added up: where it will jump (< 0: none) */
    int paused, buffering, height;
} pu_state;

typedef struct {
    int subs_on, has_subs;       /* has_subs: the stream came with soft subtitles */
    int subsize, volume;         /* percent */
    int wide;                    /* top screen 800 px */
    int has_next;                /* a next episode exists */
} pu_settings;

/* a new video: titles for the header; the screen is set up and drawn with the first status */
void playui_open(const char *show, const char *episode);
/* ~4x per second from the player and after setting changes: redraws what changed */
void playui_update(const pu_state *st, const pu_settings *s);
/* every UI loop iteration with that iteration's keys; tx/ty: touch point (read while held).
 * Returns PU_*; for PU_SEEK *seek_to gets the position picked on the progress bar. */
int playui_input(unsigned kdown, unsigned kheld, int tx, int ty, double *seek_to);
/* draw everything again on the next update (an applet like the keyboard covered the screen) */
void playui_invalidate(void);

#ifdef PLAYUI_HOST
/* host preview: the last frame as 320x240 RGB565, row-major */
const unsigned short *playui_pixels(void);
#endif
#endif
