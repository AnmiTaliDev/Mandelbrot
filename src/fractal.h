#ifndef FRACTAL_H
#define FRACTAL_H

#include <stdint.h>

#define MAX_ITER   256

#define BACKBUF_MAX_WIDTH  3840
#define BACKBUF_MAX_HEIGHT 2160
#define BACKBUF_MAX_PIXELS (BACKBUF_MAX_WIDTH * BACKBUF_MAX_HEIGHT)

#define CENTER_X  (-0.7436438870371944)
#define CENTER_Y  (0.1318259042053119)

void render_frame(double zoom);
void render_end_screen(void);
void fractal_pan(double zoom, int steps_x, int steps_y);
void fractal_reset_center(void);

#endif
