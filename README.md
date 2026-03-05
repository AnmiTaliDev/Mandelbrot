# Mandelbrot

![License: Unlicense](https://img.shields.io/badge/license-Unlicense-blue.svg)
![Arch: x86_64](https://img.shields.io/badge/arch-x86__64-green.svg)
![Type: Bare Metal](https://img.shields.io/badge/type-bare--metal-red.svg)

## About

A bare-metal render the Mandelbrot fractal.

## Dependencies

| Tool | Purpose |
|------|---------|
| `gcc` | System compiler (or `x86_64-elf-gcc` cross-compiler) |
| `nasm` | Assembler for `boot.asm` |
| `ld` | Linker |
| `xorriso` | Creates bootable ISO |
| `limine` | Bootloader |
| `qemu-system-x86_64` | Emulator for testing |
| `OVMF` | UEFI firmware for QEMU (optional, for UEFI mode) |

## Build

```bash
# Build the bootable ISO
make iso

# Clean all build artifacts
make clean
```

## Run

```bash
# BIOS mode (with KVM acceleration)
make run

# UEFI mode (requires OVMF at /usr/share/edk2/x64/OVMF.4m.fd)
make run-uefi
```

QEMU opens a graphical window showing the Mandelbrot fractal zooming in continuously. The terminal (stdio) shows serial debug output from COM1.

## Reading Serial Debug Output

Since `-serial stdio` is used, all COM1 output prints directly to the terminal where you ran `make run`.

Example output:
```
[BOOT] Mandelbrot Bare-Metal booting...
[MBOOT] Multiboot2 magic: 0x36D76289
[FB] Framebuffer: 1024x768 bpp=32 addr=0xFD000000
[BOOT] Entering render loop...
[ZOOM] Frame: 0  Zoom: 1.0000  Center: -0.7269, 0.1889
[ZOOM] Frame: 50  Zoom: 2.6915  Center: -0.7269, 0.1889
[ZOOM] Frame: 100  Zoom: 7.2446  Center: -0.7269, 0.1889
...
[RESET] Zoom reset to 1.0
```

## Boot Process

1. Limine reads the Multiboot2 header embedded in `kernel.elf`
2. Limine sets up a linear framebuffer and passes Multiboot2 info to the kernel
3. Kernel loads at physical address `0x100000` (1MB)
4. CPU is in 32-bit protected mode when `_start` is called
5. `boot.asm` checks CPUID, enables SSE2, enables PAE, builds a 4-level page table (identity maps 0–4GB with 2MB huge pages to cover the framebuffer), enables long mode via EFER MSR, loads GDT, jumps to 64-bit code
6. `kmain()` is called with the Multiboot2 info pointer

## Memory Layout

| Region | Address | Size |
|--------|---------|------|
| Kernel load / Multiboot2 header | `0x100000` | ~8KB |
| PML4 table | `0x102000` | 4KB |
| PDPT table | `0x103000` | 4KB |
| PD tables (×4, covers 0–4GB) | `0x104000` | 16KB |
| Back buffer (1024×768×4) | `0x108000` | ~3MB |
| Stack | after BSS | 64KB |

Framebuffer addresses:
- BIOS: `0xFD000000`
- UEFI: `0x80000000` (GOP)

## Math

All floating-point operations use SSE2 (double precision). There is no libm, so the following are implemented from scratch:

- `my_sqrt(x)` — Newton-Raphson with bit-hack initial estimate
- `my_log2(x)` — IEEE 754 exponent extraction + minimax polynomial
- `my_sin(x)` — Taylor series with 2π range reduction
- `my_fabs(x)` — bitmask on sign bit

## Smooth Coloring

Uses the continuous (Müller) escape count formula:
```
μ = iter + 1 − log₂(log₂(|Z|))
```
Then mapped to RGB via sinusoidal bands:
```
r = 128 + 127 × sin(0.016μ + 4.0)
g = 128 + 127 × sin(0.016μ + 2.0)
b = 128 + 127 × sin(0.016μ + 0.0)
```

## Acknowledgments

- [Limine](https://github.com/limine-bootloader/limine) — the bootloader used to load and hand off to this kernel

## License

This project is released into the public domain under [The Unlicense](https://unlicense.org). Do whatever you want with it.
