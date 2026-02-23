/*
 * Author:  AnmiTaliDev <anmitalidev@nuros.org>
 * License: The Unlicense (https://unlicense.org)
 * Project: Mandelbrot Bare-Metal x86_64
 *
 * palette.c — smooth coloring palette for the Mandelbrot renderer.
 */

#include "palette.h"
#include "math.h"
#include <stdint.h>

uint32_t palette_color(double mu) {
    double r = 128.0 + 127.0 * my_sin(0.016 * mu + 4.0);
    double g = 128.0 + 127.0 * my_sin(0.016 * mu + 2.0);
    double b = 128.0 + 127.0 * my_sin(0.016 * mu + 0.0);

    int ri = (int)r; if (ri < 0) ri = 0; if (ri > 255) ri = 255;
    int gi = (int)g; if (gi < 0) gi = 0; if (gi > 255) gi = 255;
    int bi = (int)b; if (bi < 0) bi = 0; if (bi > 255) bi = 255;

    return ((uint32_t)ri << 16) | ((uint32_t)gi << 8) | (uint32_t)bi;
}
