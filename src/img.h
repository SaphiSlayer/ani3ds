#ifndef IMG_H
#define IMG_H
/* pictures from the web for the graphical interface: downloaded and decoded (JPEG, PNG) by
 * background threads, shown as citro2d images, kept in a small cache. */
#include <citro2d.h>

enum { IMG_COVER, IMG_BACKDROP, IMG_STILL, IMG_COVER_BG };

void img_init(void);
int img_exit(void);                 /* threads that did not stop (still in a download) */
void img_enable(int on);            /* off: img_get returns NULL and nothing is downloaded */
/* the picture if it is on the GPU, else NULL (and it gets queued). alpha: fade-in 0..1 (may be NULL) */
const C2D_Image *img_get(const char *url, int kind, float *alpha);
void img_frame(void);               /* once per drawn frame, before the img_get calls */
int img_poll(void);                 /* main thread: put decoded pictures on the GPU; 1 = something new to show */
int img_fading(void);               /* a picture drawn in the last frame is still fading in */
void img_drop_textures(void);       /* free all GPU copies (keeps the files in RAM) and stop loading */
void img_resume(void);              /* loading allowed again (after img_drop_textures) */
void img_trim(size_t keep);         /* forget downloaded files beyond keep bytes (oldest first) */
#endif
