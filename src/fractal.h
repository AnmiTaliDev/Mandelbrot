#ifndef FRACTAL_H
#define FRACTAL_H

#include <stdint.h>

#define MAX_ITER   256
#define MAX_WIDTH  1024
#define MAX_HEIGHT 768

#define CENTER_X  (-0.7436438870371944)
#define CENTER_Y  (0.1318259042053119)

void render_frame(double zoom);
void render_end_screen(void);

#endif
