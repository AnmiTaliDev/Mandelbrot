#include "keyboard.h"
#include "idt.h"
#include <stdint.h>

#define PIC1_CMD  0x20
#define PIC1_DATA 0x21
#define PIC2_CMD  0xA0
#define PIC2_DATA 0xA1
#define PIC_EOI   0x20

#define PIC1_VECTOR_BASE 0x20
#define PIC2_VECTOR_BASE 0x28
#define IRQ1_VECTOR      (PIC1_VECTOR_BASE + 1)

#define KBD_DATA_PORT 0x60

#define SC_EXTENDED_PREFIX 0xE0
#define SC_RELEASED_BIT    0x80

#define SC_ARROW_UP    0x48
#define SC_ARROW_LEFT  0x4B
#define SC_ARROW_RIGHT 0x4D
#define SC_ARROW_DOWN  0x50

#define SC_KEYPAD_PLUS  0x4E
#define SC_KEYPAD_MINUS 0x4A
#define SC_EQUALS       0x0D
#define SC_MINUS        0x0C
#define SC_SPACE        0x39

extern void isr_irq1(void);

static volatile int s_extended   = 0;
static volatile int s_zoom_delta = 0;
static volatile int s_pan_x      = 0;
static volatile int s_pan_y      = 0;
static volatile int s_paused     = 0;

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void io_wait(void) {
    outb(0x80, 0);
}

static void pic_remap(void) {
    outb(PIC1_CMD, 0x11);
    io_wait();
    outb(PIC2_CMD, 0x11);
    io_wait();
    outb(PIC1_DATA, PIC1_VECTOR_BASE);
    io_wait();
    outb(PIC2_DATA, PIC2_VECTOR_BASE);
    io_wait();
    outb(PIC1_DATA, 4);
    io_wait();
    outb(PIC2_DATA, 2);
    io_wait();
    outb(PIC1_DATA, 0x01);
    io_wait();
    outb(PIC2_DATA, 0x01);
    io_wait();

    outb(PIC1_DATA, 0xFD);
    outb(PIC2_DATA, 0xFF);
}

void keyboard_irq_handler(void) {
    uint8_t sc = inb(KBD_DATA_PORT);

    if (sc == SC_EXTENDED_PREFIX) {
        s_extended = 1;
        outb(PIC1_CMD, PIC_EOI);
        return;
    }

    int released    = (sc & SC_RELEASED_BIT) != 0;
    uint8_t code     = sc & ~SC_RELEASED_BIT;
    int extended     = s_extended;
    s_extended = 0;

    if (!released) {
        if (extended) {
            switch (code) {
                case SC_ARROW_UP:    s_pan_y--; break;
                case SC_ARROW_DOWN:  s_pan_y++; break;
                case SC_ARROW_LEFT:  s_pan_x--; break;
                case SC_ARROW_RIGHT: s_pan_x++; break;
            }
        }

        switch (code) {
            case SC_KEYPAD_PLUS:
            case SC_EQUALS:       s_zoom_delta++; break;
            case SC_KEYPAD_MINUS:
            case SC_MINUS:        s_zoom_delta--; break;
            case SC_SPACE:        s_paused = !s_paused; break;
        }
    }

    outb(PIC1_CMD, PIC_EOI);
}

void keyboard_init(void) {
    pic_remap();
    idt_set_gate(IRQ1_VECTOR, isr_irq1);
}

int keyboard_take_zoom_delta(void) {
    int delta = s_zoom_delta;
    s_zoom_delta = 0;
    return delta;
}

void keyboard_take_pan(int *steps_x, int *steps_y) {
    *steps_x = s_pan_x;
    *steps_y = s_pan_y;
    s_pan_x = 0;
    s_pan_y = 0;
}

int keyboard_paused(void) {
    return s_paused;
}
