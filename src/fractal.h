/*
 * Author:  AnmiTaliDev <anmitalidev@nuros.org>
 * License: The Unlicense (https://unlicense.org)
 * Project: Mandelbrot Bare-Metal x86_64
 *
 * fractal.h — Mandelbrot escape-time computation and frame rendering.
 */

#ifndef FRACTAL_H
#define FRACTAL_H

#include <stdint.h>

#define MAX_ITER   256
#define MAX_WIDTH  1024
#define MAX_HEIGHT 768

#define CENTER_X  (-0.7436438870371944)
#define CENTER_Y  (0.1318259042053119)

/*
 * render_frame — render one full frame at the given zoom level.
 *
 * Writes pixels into an internal back-buffer, then blits the result
 * to the framebuffer in a single pass to avoid tearing.
 */
void render_frame(double zoom);

/*
 * render_end_screen — display "END" centered on screen, hold for ~3s worth
 * of busy-spin, then return so the caller can restart the animation.
 */
void render_end_screen(void);

#endif
