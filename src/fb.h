/*
 * Author:  AnmiTaliDev <anmitalidev@nuros.org>
 * License: The Unlicense (https://unlicense.org)
 * Project: Mandelbrot Bare-Metal x86_64
 *
 * fb.h — framebuffer initialisation and accessors.
 *
 * Parses the Multiboot2 info structure to find the linear framebuffer
 * tag and exposes the framebuffer parameters to the rest of the kernel.
 */

#ifndef FB_H
#define FB_H

#include <stdint.h>

/*
 * fb_init — parse Multiboot2 info and populate the framebuffer state.
 * Returns 1 on success, 0 if no framebuffer tag was found or the magic
 * value is wrong.
 */
int fb_init(uint32_t mb2_info_phys, uint32_t mb2_magic);

volatile uint32_t *fb_addr(void);
uint32_t           fb_width(void);
uint32_t           fb_height(void);
uint32_t           fb_pitch(void);
uint32_t           fb_bpp(void);

#endif
