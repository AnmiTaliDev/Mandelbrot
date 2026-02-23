/*
 * Author:  AnmiTaliDev <anmitalidev@nuros.org>
 * License: The Unlicense (https://unlicense.org)
 * Project: Mandelbrot Bare-Metal x86_64
 *
 * fb.c — framebuffer initialisation via Multiboot2 info parsing.
 */

#include "fb.h"
#include "serial.h"
#include <stdint.h>

#define MULTIBOOT2_MAGIC_RESPONSE  0x36D76289
#define MB2_TAG_END                0
#define MB2_TAG_FRAMEBUFFER        8

typedef struct __attribute__((packed)) {
    uint32_t type;
    uint32_t size;
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch;
    uint32_t framebuffer_width;
    uint32_t framebuffer_height;
    uint8_t  framebuffer_bpp;
    uint8_t  framebuffer_type;
    uint16_t reserved;
} mb2_tag_framebuffer_t;

typedef struct __attribute__((packed)) {
    uint32_t type;
    uint32_t size;
} mb2_tag_t;

typedef struct __attribute__((packed)) {
    uint32_t total_size;
    uint32_t reserved;
} mb2_info_t;

static volatile uint32_t *s_addr   = 0;
static uint32_t           s_width  = 0;
static uint32_t           s_height = 0;
static uint32_t           s_pitch  = 0;
static uint32_t           s_bpp    = 0;

int fb_init(uint32_t mb2_info_phys, uint32_t mb2_magic) {
    serial_puts("[MB2] magic: ");
    serial_print_hex((uint64_t)mb2_magic);
    serial_puts("\n");

    if (mb2_magic != MULTIBOOT2_MAGIC_RESPONSE) {
        serial_puts("[MB2] bad magic\n");
        return 0;
    }

    mb2_info_t *info = (mb2_info_t *)(uint64_t)mb2_info_phys;
    uint8_t *ptr = (uint8_t *)info + 8;
    uint8_t *end = (uint8_t *)info + info->total_size;

    while (ptr < end) {
        mb2_tag_t *tag = (mb2_tag_t *)ptr;
        if (tag->type == MB2_TAG_END) break;

        if (tag->type == MB2_TAG_FRAMEBUFFER) {
            mb2_tag_framebuffer_t *fb = (mb2_tag_framebuffer_t *)tag;
            s_addr   = (volatile uint32_t *)(uintptr_t)fb->framebuffer_addr;
            s_width  = fb->framebuffer_width;
            s_height = fb->framebuffer_height;
            s_pitch  = fb->framebuffer_pitch;
            s_bpp    = fb->framebuffer_bpp;

            serial_puts("[FB] ");
            serial_print_uint(s_width);
            serial_puts("x");
            serial_print_uint(s_height);
            serial_puts(" bpp=");
            serial_print_uint(s_bpp);
            serial_puts(" addr=");
            serial_print_hex(fb->framebuffer_addr);
            serial_puts("\n");
            return 1;
        }

        ptr += (tag->size + 7) & ~7U;
    }

    serial_puts("[FB] no framebuffer tag\n");
    return 0;
}

volatile uint32_t *fb_addr(void)   { return s_addr;   }
uint32_t           fb_width(void)  { return s_width;  }
uint32_t           fb_height(void) { return s_height; }
uint32_t           fb_pitch(void)  { return s_pitch;  }
uint32_t           fb_bpp(void)    { return s_bpp;    }
