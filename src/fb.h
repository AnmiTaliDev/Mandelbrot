#ifndef FB_H
#define FB_H

#include <stdint.h>

int fb_init(uint32_t mb2_info_phys, uint32_t mb2_magic);

volatile uint32_t *fb_addr(void);
uint32_t           fb_width(void);
uint32_t           fb_height(void);
uint32_t           fb_pitch(void);
uint32_t           fb_bpp(void);

#endif
