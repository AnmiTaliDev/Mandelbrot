OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)

KERNEL_LOAD_ADDR = 0x100000;

ENTRY(_start)

SECTIONS
{
    . = KERNEL_LOAD_ADDR;

    _kernel_start = .;

    .boot :
    {
        KEEP(*(.boot))
    }

    . = ALIGN(16);
    .text :
    {
        *(.text)
        *(.text.*)
    }

    . = ALIGN(16);
    .rodata :
    {
        *(.rodata)
        *(.rodata.*)
    }

    . = ALIGN(16);
    .data :
    {
        *(.data)
        *(.data.*)
    }

    . = ALIGN(4096);
    .bss :
    {
        build/boot.o(.bss)
        *(.bss)
        *(.bss.*)
        *(COMMON)
    }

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
