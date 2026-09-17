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

BUILD   := build
ISODIR  := $(BUILD)/isoroot
BOOTDIR := $(ISODIR)/boot

KERNEL  := $(BUILD)/kernel.elf
ISO     := mandelbrot.iso

ASM_SRC := boot/boot.asm \
            boot/isr.asm
C_SRC   := src/mandelbrot.c \
            src/fb.c \
            src/fractal.c \
            src/palette.c \
            src/math.c \
            src/serial.c \
            src/idt.c \
            src/keyboard.c

ASM_OBJ := $(patsubst boot/%.asm, $(BUILD)/%.o, $(ASM_SRC))
C_OBJ   := $(patsubst src/%.c, $(BUILD)/%.o, $(C_SRC))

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

ASFLAGS := -f elf64

LDFLAGS := -T linker.ld \
            -nostdlib \
            -z max-page-size=0x1000

OVMF    := /usr/share/edk2/x64/OVMF.4m.fd
QFLAGS  := -cdrom $(ISO) \
            -serial stdio \
            -m 128M \
            -vga std \
            -no-reboot \
            -no-shutdown

.PHONY: all iso run run-uefi clean

all: $(KERNEL)

$(KERNEL): $(ASM_OBJ) $(C_OBJ) linker.ld | $(BUILD)
	@echo "[LD]  Linking $@"
	$(LD) $(LDFLAGS) -o $@ $(ASM_OBJ) $(C_OBJ)

$(BUILD)/%.o: boot/%.asm | $(BUILD)
	@echo "[AS]  Assembling $<"
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD)/%.o: src/%.c | $(BUILD)
	@echo "[CC]  Compiling $<"
	$(CC) $(CFLAGS) -c -o $@ $<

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

run: iso
	@echo "[QEMU] Booting $(ISO) (BIOS)..."
	$(QEMU) $(QFLAGS) -enable-kvm

run-uefi: iso
	@echo "[QEMU] Booting $(ISO) (UEFI)..."
	$(QEMU) $(QFLAGS) -bios $(OVMF)

$(BUILD):
	@mkdir -p $(BUILD)

clean:
	@echo "[CLEAN] Removing build artifacts..."
	@rm -rf $(BUILD) $(ISO)
	@echo "[CLEAN] Done."
