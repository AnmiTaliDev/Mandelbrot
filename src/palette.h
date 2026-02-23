/*
 * Author:  AnmiTaliDev <anmitalidev@nuros.org>
 * License: The Unlicense (https://unlicense.org)
 * Project: Mandelbrot Bare-Metal x86_64
 *
 * palette.h — smooth coloring palette for the Mandelbrot renderer.
 */

#ifndef PALETTE_H
#define PALETTE_H

#include <stdint.h>

/*
 * palette_color — map a continuous escape value to a packed XRGB32 color.
 *
 * Uses three phase-shifted sine waves to produce smooth color bands:
 *   r = 128 + 127 * sin(0.016 * mu + 4.0)
 *   g = 128 + 127 * sin(0.016 * mu + 2.0)
 *   b = 128 + 127 * sin(0.016 * mu + 0.0)
 */
uint32_t palette_color(double mu);

#endif
