# Author:  AnmiTaliDev <anmitalidev@nuros.org>
# License: The Unlicense (https://unlicense.org)
# Project: Mandelbrot Bare-Metal x86_64

# ── Toolchain ────────────────────────────────────────────────────────────────
ifneq ($(shell which x86_64-elf-gcc 2>/dev/null),)
    CC  := x86_64-elf-gcc
    LD  := x86_64-elf-ld
else
    CC  := gcc
    LD  := ld
    $(info [INFO] x86_64-elf-gcc not found, falling back to system gcc/ld)
endif
AS      := nasm
QEMU    := qemu-system-x86_64
LIMINE  := /usr/share/limine

# ── Directories ──────────────────────────────────────────────────────────────
BUILD   := build
ISODIR  := $(BUILD)/isoroot
BOOTDIR := $(ISODIR)/boot

# ── Output files ─────────────────────────────────────────────────────────────
KERNEL  := $(BUILD)/kernel.elf
ISO     := mandelbrot.iso

# ── Source files ─────────────────────────────────────────────────────────────
ASM_SRC := boot/boot.asm
C_SRC   := src/mandelbrot.c \
            src/fb.c \
            src/fractal.c \
            src/palette.c \
            src/math.c \
            src/serial.c

# ── Object files ─────────────────────────────────────────────────────────────
ASM_OBJ := $(BUILD)/boot.o
C_OBJ   := $(patsubst src/%.c, $(BUILD)/%.o, $(C_SRC))

# ── Compiler flags ───────────────────────────────────────────────────────────
CFLAGS  := -ffreestanding \
            -fno-builtin \
            -fno-stack-protector \
            -mno-red-zone \
            -msse2 \
            -mfpmath=sse \
            -O2 \
            -std=c11 \
            -Wall \
            -Wextra \
            -I src

# ── Assembler flags ──────────────────────────────────────────────────────────
ASFLAGS := -f elf64

# ── Linker flags ─────────────────────────────────────────────────────────────
LDFLAGS := -T linker.ld \
            -nostdlib \
            -z max-page-size=0x1000

# ── QEMU flags ───────────────────────────────────────────────────────────────
OVMF    := /usr/share/edk2/x64/OVMF.4m.fd
QFLAGS  := -cdrom $(ISO) \
            -serial stdio \
            -m 128M \
            -vga std \
            -no-reboot \
            -no-shutdown

# ─────────────────────────────────────────────────────────────────────────────
.PHONY: all iso run run-uefi clean

all: $(KERNEL)

# ── Link kernel ELF ──────────────────────────────────────────────────────────
$(KERNEL): $(ASM_OBJ) $(C_OBJ) linker.ld | $(BUILD)
	@echo "[LD]  Linking $@"
	$(LD) $(LDFLAGS) -o $@ $(ASM_OBJ) $(C_OBJ)

# ── Assemble boot.asm ────────────────────────────────────────────────────────
$(ASM_OBJ): boot/boot.asm | $(BUILD)
	@echo "[AS]  Assembling $<"
	$(AS) $(ASFLAGS) -o $@ $<

# ── Compile C sources ────────────────────────────────────────────────────────
$(BUILD)/%.o: src/%.c | $(BUILD)
	@echo "[CC]  Compiling $<"
	$(CC) $(CFLAGS) -c -o $@ $<

# ── Create ISO with Limine ───────────────────────────────────────────────────
# Layout inside the ISO:
#   /boot/kernel.elf          — our kernel
#   /boot/limine.conf         — Limine config
#   /boot/limine/             — Limine BIOS support files
#   /EFI/BOOT/BOOTX64.EFI    — Limine UEFI bootloader
iso: $(KERNEL)
	@echo "[ISO] Preparing ISO directory structure..."
	@mkdir -p $(BOOTDIR)/limine
	@mkdir -p $(ISODIR)/EFI/BOOT
	@cp $(KERNEL)           $(BOOTDIR)/kernel.elf
	@cp boot/limine.conf    $(BOOTDIR)/limine.conf
	@cp $(LIMINE)/limine-bios.sys      $(BOOTDIR)/limine/
	@cp $(LIMINE)/limine-bios-cd.bin   $(BOOTDIR)/limine/
	@cp $(LIMINE)/limine-uefi-cd.bin   $(BOOTDIR)/limine/
	@cp $(LIMINE)/BOOTX64.EFI          $(ISODIR)/EFI/BOOT/
	@echo "[ISO] Running xorriso..."
	xorriso -as mkisofs \
	    -b boot/limine/limine-bios-cd.bin \
	    -no-emul-boot -boot-load-size 4 -boot-info-table \
	    --efi-boot boot/limine/limine-uefi-cd.bin \
	    -efi-boot-part --efi-boot-image \
	    --protective-msdos-label \
	    $(ISODIR) -o $(ISO)
	@echo "[ISO] Installing Limine BIOS MBR..."
	limine bios-install $(ISO)
	@echo "[ISO] Created $(ISO)"

# ── Run in QEMU (legacy BIOS) ────────────────────────────────────────────────
run: iso
	@echo "[QEMU] Booting $(ISO) (BIOS)..."
	$(QEMU) $(QFLAGS) -enable-kvm

# ── Run in QEMU with UEFI (OVMF) ────────────────────────────────────────────
run-uefi: iso
	@echo "[QEMU] Booting $(ISO) (UEFI)..."
	$(QEMU) $(QFLAGS) -bios $(OVMF)

# ── Create build directory ───────────────────────────────────────────────────
$(BUILD):
	@mkdir -p $(BUILD)

# ── Clean ────────────────────────────────────────────────────────────────────
clean:
	@echo "[CLEAN] Removing build artifacts..."
	@rm -rf $(BUILD) $(ISO)
	@echo "[CLEAN] Done."
