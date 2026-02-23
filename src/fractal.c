/*
 * Author:  AnmiTaliDev <anmitalidev@nuros.org>
 * License: The Unlicense (https://unlicense.org)
 * Project: Mandelbrot Bare-Metal x86_64
 *
 * fractal.c — Mandelbrot escape-time computation and frame rendering.
 *
 * Smooth coloring uses the continuous escape count (Müller formula):
 *   mu = iter + 1 - log2(log2(|Z|))
 * This eliminates the discrete banding of integer iteration counts.
 */

#include "fractal.h"
#include "palette.h"
#include "math.h"
#include "fb.h"
#include <stdint.h>

/* 8×16 bitmap glyphs for R, E, S, E, T (MSB = leftmost pixel) */
static const uint8_t glyph_R[16] = {
    0xFC, 0xFE, 0x86, 0x83, 0x83, 0x86, 0xFE, 0xFC,
    0xF8, 0xCC, 0xC6, 0x83, 0x83, 0x83, 0x83, 0x00
};
static const uint8_t glyph_E[16] = {
    0xFF, 0x80, 0x80, 0x80, 0x80, 0xF8, 0xF8, 0x80,
    0x80, 0x80, 0x80, 0x80, 0x80, 0xFF, 0xFF, 0x00
};
static const uint8_t glyph_S[16] = {
    0x7F, 0xFF, 0x80, 0x80, 0x80, 0xFE, 0xFF, 0x01,
    0x01, 0x01, 0x01, 0x01, 0xFF, 0xFE, 0x00, 0x00
};
static const uint8_t glyph_T[16] = {
    0xFF, 0xFF, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18,
    0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x00, 0x00
};

#define GLYPH_W   8
#define GLYPH_H   16
#define GLYPH_GAP 4
#define TEXT_LEN  5   /* "RESET" */
#define HOLD_ITERS 400000000UL

static uint32_t g_backbuf[MAX_HEIGHT][MAX_WIDTH];

static void *my_memcpy(void *dst, const void *src, uint64_t n) {
    uint64_t       *d64 = (uint64_t *)dst;
    const uint64_t *s64 = (const uint64_t *)src;
    uint64_t words = n >> 3;
    while (words--) *d64++ = *s64++;
    uint8_t       *db = (uint8_t *)d64;
    const uint8_t *sb = (const uint8_t *)s64;
    uint64_t rem = n & 7;
    while (rem--) *db++ = *sb++;
    return dst;
}

static uint32_t mandelbrot_pixel(double cx, double cy) {
    double zx = 0.0, zy = 0.0;
    double zx2, zy2;
    int iter;

    for (iter = 0; iter < MAX_ITER; iter++) {
        zx2 = zx * zx;
        zy2 = zy * zy;
        if (zx2 + zy2 > 4.0) {
            double modulus = my_sqrt(zx2 + zy2);
            double mu = (double)iter + 1.0 - my_log2(my_log2(modulus));
            return palette_color(mu);
        }
        zy = 2.0 * zx * zy + cy;
        zx = zx2 - zy2 + cx;
    }

    return 0x00000000;
}

void render_frame(double zoom) {
    uint32_t w     = fb_width();
    uint32_t h     = fb_height();
    uint32_t pitch = fb_pitch();

    double view_width  = 4.0 / zoom;
    double view_height = view_width * (double)h / (double)w;
    double cx_start    = CENTER_X - view_width  * 0.5;
    double cy_start    = CENTER_Y - view_height * 0.5;
    double dx          = view_width  / (double)w;
    double dy          = view_height / (double)h;

    for (uint32_t py = 0; py < h && py < MAX_HEIGHT; py++) {
        double cy = cy_start + (double)py * dy;
        for (uint32_t px = 0; px < w && px < MAX_WIDTH; px++) {
            double cx = cx_start + (double)px * dx;
            g_backbuf[py][px] = mandelbrot_pixel(cx, cy);
        }
    }

    uint8_t *fb_row = (uint8_t *)fb_addr();
    for (uint32_t py = 0; py < h && py < MAX_HEIGHT; py++) {
        my_memcpy(fb_row, g_backbuf[py], (uint64_t)w * 4);
        fb_row += pitch;
    }
}

void render_end_screen(void) {
    volatile uint32_t *fb   = fb_addr();
    uint32_t           w    = fb_width();
    uint32_t           h    = fb_height();
    uint32_t           pitch = fb_pitch();

    /* Fill screen black */
    for (uint32_t py = 0; py < h && py < MAX_HEIGHT; py++) {
        volatile uint32_t *row =
            (volatile uint32_t *)((uint8_t *)fb + py * pitch);
        for (uint32_t px = 0; px < w && px < MAX_WIDTH; px++)
            row[px] = 0x00000000;
    }

    /* Render "END" centered, scaled ×8 for readability */
    const uint8_t *glyphs[TEXT_LEN] = { glyph_R, glyph_E, glyph_S, glyph_E, glyph_T };
    uint32_t text_w = TEXT_LEN * GLYPH_W + (TEXT_LEN - 1) * GLYPH_GAP;
    uint32_t scale = 8;
    uint32_t big_w = text_w * scale;
    uint32_t big_h = GLYPH_H * scale;
    uint32_t bx = (w > big_w) ? (w - big_w) / 2 : 0;
    uint32_t by = (h > big_h) ? (h - big_h) / 2 : 0;

    for (int i = 0; i < TEXT_LEN; i++) {
        uint32_t gx = bx + (uint32_t)i * (GLYPH_W + GLYPH_GAP) * scale;
        for (int row = 0; row < 16; row++) {
            uint8_t bits = glyphs[i][row];
            for (int col = 0; col < 8; col++) {
                if (!(bits & (0x80 >> col))) continue;
                for (uint32_t sy = 0; sy < scale; sy++) {
                    for (uint32_t sx = 0; sx < scale; sx++) {
                        uint32_t px = gx + (uint32_t)col * scale + sx;
                        uint32_t py = by + (uint32_t)row * scale + sy;
                        if (px >= w || py >= h) continue;
                        volatile uint32_t *p =
                            (volatile uint32_t *)((uint8_t *)fb +
                            py * pitch + px * 4);
                        *p = 0xFFFFFFFF;
                    }
                }
            }
        }
    }

    /* Busy-wait to hold the screen */
    volatile uint64_t cnt = HOLD_ITERS;
    while (cnt--) __asm__("pause");
}
