/*
 * Author:  AnmiTaliDev <anmitalidev@nuros.org>
 * License: The Unlicense (https://unlicense.org)
 * Project: Mandelbrot Bare-Metal x86_64
 *
 * serial.c — COM1 (0x3F8) serial port driver.
 *
 * Drives the 16550A UART directly via x86 port I/O.
 * QEMU exposes this as stdout when launched with -serial stdio.
 */

#include "serial.h"
#include <stdint.h>

#define UART_DATA   0
#define UART_IER    1
#define UART_FCR    2
#define UART_LCR    3
#define UART_MCR    4
#define UART_LSR    5
#define UART_DLL    0
#define UART_DLH    1

#define LSR_THR_EMPTY  (1 << 5)
#define LCR_8N1        0x03
#define LCR_DLAB       0x80

static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

void serial_init(void) {
    outb(SERIAL_COM1_BASE + UART_IER, 0x00);
    outb(SERIAL_COM1_BASE + UART_LCR, LCR_DLAB);
    outb(SERIAL_COM1_BASE + UART_DLL, 0x01);
    outb(SERIAL_COM1_BASE + UART_DLH, 0x00);
    outb(SERIAL_COM1_BASE + UART_LCR, LCR_8N1);
    outb(SERIAL_COM1_BASE + UART_FCR, 0xC7);
    outb(SERIAL_COM1_BASE + UART_MCR, 0x03);
}

void serial_putc(char c) {
    while ((inb(SERIAL_COM1_BASE + UART_LSR) & LSR_THR_EMPTY) == 0)
        ;
    outb(SERIAL_COM1_BASE + UART_DATA, (uint8_t)c);
}

void serial_puts(const char *s) {
    while (*s) {
        if (*s == '\n') serial_putc('\r');
        serial_putc(*s++);
    }
}

void serial_print_uint(uint64_t n) {
    char buf[21];
    int  i = 20;
    buf[i] = '\0';
    if (n == 0) { serial_putc('0'); return; }
    while (n > 0 && i > 0) {
        buf[--i] = '0' + (char)(n % 10);
        n /= 10;
    }
    serial_puts(&buf[i]);
}

void serial_print_hex(uint64_t n) {
    static const char hex[] = "0123456789ABCDEF";
    char buf[19];
    int i = 18;
    buf[i] = '\0';
    if (n == 0) { serial_puts("0x0"); return; }
    while (n > 0 && i > 2) {
        buf[--i] = hex[n & 0xF];
        n >>= 4;
    }
    buf[--i] = 'x';
    buf[--i] = '0';
    serial_puts(&buf[i]);
}
