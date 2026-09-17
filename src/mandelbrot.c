#include "serial.h"
#include "idt.h"
#include "keyboard.h"
#include "fb.h"
#include "fractal.h"
#include <stdint.h>

#define ZOOM_INITIAL     1.0
#define ZOOM_STEP        1.03
#define ZOOM_MAX         1e6
#define MANUAL_ZOOM_STEP 1.5

static void serial_print_double(double v) {
    if (v < 0.0) { serial_putc('-'); v = -v; }
    uint64_t int_part = (uint64_t)v;
    double   frac     = v - (double)int_part;
    serial_print_uint(int_part);
    serial_putc('.');
    for (int i = 0; i < 4; i++) {
        frac *= 10.0;
        int digit = (int)frac;
        serial_putc('0' + digit);
        frac -= (double)digit;
    }
}

void kmain(uint32_t mb2_info, uint32_t mb2_magic) {
    serial_init();
    serial_puts("[BOOT] Mandelbrot Bare-Metal\n");

    idt_init();
    serial_puts("[BOOT] IDT initialized\n");

    keyboard_init();
    __asm__ volatile ("sti");
    serial_puts("[BOOT] keyboard initialized\n");

    if (!fb_init(mb2_info, mb2_magic)) {
        serial_puts("[BOOT] FATAL: no framebuffer\n");
        for (;;) __asm__("hlt");
    }

    double   zoom      = ZOOM_INITIAL;
    int      zooming_in = 1;
    uint64_t frame     = 0;

    serial_puts("[BOOT] entering render loop\n");

    for (;;) {
        if (keyboard_paused()) continue;

        int zoom_delta = keyboard_take_zoom_delta();
        while (zoom_delta > 0) { zoom *= MANUAL_ZOOM_STEP; zoom_delta--; }
        while (zoom_delta < 0) { zoom /= MANUAL_ZOOM_STEP; zoom_delta++; }
        if (zoom < ZOOM_INITIAL) zoom = ZOOM_INITIAL;
        if (zoom > ZOOM_MAX)     zoom = ZOOM_MAX;

        int pan_x, pan_y;
        keyboard_take_pan(&pan_x, &pan_y);
        if (pan_x || pan_y) fractal_pan(zoom, pan_x, pan_y);

        if (frame % 50 == 0) {
            serial_puts("[ZOOM] frame=");
            serial_print_uint(frame);
            serial_puts(zooming_in ? " in  zoom=" : " out zoom=");
            serial_print_double(zoom);
            serial_puts("\n");
        }

        render_frame(zoom);

        if (zooming_in) zoom *= ZOOM_STEP;
        else            zoom /= ZOOM_STEP;

        if (zooming_in && zoom >= ZOOM_MAX) {
            zooming_in = 0;
            serial_puts("[ZOOM] reversing\n");
        } else if (!zooming_in && zoom <= ZOOM_INITIAL) {
            zoom = ZOOM_INITIAL;
            zooming_in = 1;
            fractal_reset_center();
            serial_puts("[ZOOM] end screen\n");
            render_end_screen();
            serial_puts("[ZOOM] reset\n");
        }

        frame++;
    }
}
