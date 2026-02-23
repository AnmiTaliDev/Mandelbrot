/*
 * Author:  AnmiTaliDev <anmitalidev@nuros.org>
 * License: The Unlicense (https://unlicense.org)
 * Project: Mandelbrot Bare-Metal x86_64
 *
 * serial.h — COM1 serial port debug output.
 */

#ifndef SERIAL_H
#define SERIAL_H

#include <stdint.h>

#define SERIAL_COM1_BASE  0x3F8

void serial_init(void);
void serial_putc(char c);
void serial_puts(const char *s);
void serial_print_uint(uint64_t n);
void serial_print_hex(uint64_t n);

#endif
