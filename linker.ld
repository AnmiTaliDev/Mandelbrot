OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)

KERNEL_LOAD_ADDR = 0x100000;

ENTRY(_start)

PHDRS
{
    text   PT_LOAD FLAGS(5);
    rodata PT_LOAD FLAGS(4);
    data   PT_LOAD FLAGS(6);
}

SECTIONS
{
    . = KERNEL_LOAD_ADDR;

    _kernel_start = .;

    .boot :
    {
        KEEP(*(.boot))
    } :text

    . = ALIGN(4096);
    .text :
    {
        *(.text)
        *(.text.*)
    } :text

    . = ALIGN(4096);
    .rodata :
    {
        *(.rodata)
        *(.rodata.*)
    } :rodata

    . = ALIGN(4096);
    .data :
    {
        *(.data)
        *(.data.*)
    } :data

    . = ALIGN(4096);
    .bss :
    {
        build/boot.o(.bss)
        *(.bss)
        *(.bss.*)
        *(COMMON)
    } :data

    . = ALIGN(16);
    .kstack :
    {
        *(.kstack)
    } :data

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
