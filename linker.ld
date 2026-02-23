/*
 * Author:  AnmiTaliDev <anmitalidev@nuros.org>
 * License: The Unlicense (https://unlicense.org)
 * Project: Mandelbrot Bare-Metal x86_64
 *
 * linker.ld — GNU ld linker script for bare-metal x86_64 kernel.
 *
 * The kernel is loaded by Limine (multiboot2 protocol) at physical
 * address 1MB (0x100000).
 *
 * Section order:
 *   .boot   — Multiboot2 header + early bootstrap code (must be first!)
 *   .text   — kernel code
 *   .rodata — read-only data (GDT descriptor, string literals, LUT)
 *   .data   — initialized data
 *   .bss    — uninitialized data (page tables, stack, back buffer)
 */

OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)

KERNEL_LOAD_ADDR = 0x100000;

ENTRY(_start)

SECTIONS
{
    . = KERNEL_LOAD_ADDR;

    _kernel_start = .;

    /* ── .boot ─────────────────────────────────────────────────
       The Multiboot2 header MUST appear within the first 32KB of
       the ELF image. KEEP prevents the linker from discarding it
       as unused. boot.asm's .boot section contains the header. */
    .boot :
    {
        KEEP(*(.boot))
    }

    /* ── .text ─────────────────────────────────────────────────
       All executable code. */
    . = ALIGN(16);
    .text :
    {
        *(.text)
        *(.text.*)
    }

    /* ── .rodata ───────────────────────────────────────────────
       Read-only data: GDT pointer, string literals, LUT. */
    . = ALIGN(16);
    .rodata :
    {
        *(.rodata)
        *(.rodata.*)
    }

    /* ── .data ─────────────────────────────────────────────────
       Initialized global/static variables. */
    . = ALIGN(16);
    .data :
    {
        *(.data)
        *(.data.*)
    }

    /* ── .bss ──────────────────────────────────────────────────
       Uninitialized (zero-initialized) data.
       Aligned to 4096 bytes because the page tables and the
       static back buffer live here and must be page-aligned.
       Order: boot.o BSS first (page tables), then C BSS (back buffer). */
    . = ALIGN(4096);
    .bss :
    {
        build/boot.o(.bss)
        *(.bss)
        *(.bss.*)
        *(COMMON)
    }

    /* ── .kstack ────────────────────────────────────────────────
       Kernel stack — placed LAST, after the 3MB back-buffer,
       so it does not overlap with the Multiboot2 info structure
       that Limine places in low memory. */
    . = ALIGN(16);
    .kstack :
    {
        *(.kstack)
    }

    . = ALIGN(4096);
    _kernel_end = .;

    /DISCARD/ :
    {
        *(.eh_frame)
        *(.eh_frame_hdr)
        *(.comment)
        *(.note.*)
    }
}
