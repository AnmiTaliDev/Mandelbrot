bits 32

MULTIBOOT2_MAGIC        equ 0xE85250D6
MULTIBOOT2_ARCH_I386    equ 0
MULTIBOOT2_HEADER_LEN   equ (mb2_header_end - mb2_header_start)
MULTIBOOT2_CHECKSUM     equ -(MULTIBOOT2_MAGIC + MULTIBOOT2_ARCH_I386 + MULTIBOOT2_HEADER_LEN)

MB2_TAG_FRAMEBUFFER     equ 5
MB2_TAG_END             equ 0

section .boot
align 8
mb2_header_start:
    dd MULTIBOOT2_MAGIC
    dd MULTIBOOT2_ARCH_I386
    dd MULTIBOOT2_HEADER_LEN
    dd MULTIBOOT2_CHECKSUM

align 8
mb2_tag_fb_start:
    dw MB2_TAG_FRAMEBUFFER
    dw 1
    dd (mb2_tag_fb_end - mb2_tag_fb_start)
    dd 1024
    dd 768
    dd 32
mb2_tag_fb_end:

align 8
mb2_tag_end_start:
    dw MB2_TAG_END
    dw 0
    dd 8
mb2_tag_end_end:

mb2_header_end:

section .text
global _start
_start:
    cli

    mov edi, ebx
    mov esi, eax

    mov esp, stack_top

    pushfd
    pop eax
    mov ecx, eax
    xor eax, (1 << 21)
    push eax
    popfd
    pushfd
    pop eax
    xor eax, ecx
    test eax, (1 << 21)
    jz .no_cpuid

    mov eax, 0x80000000
    cpuid
    cmp eax, 0x80000001
    jb .no_long_mode

    mov eax, 0x80000001
    cpuid
    test edx, (1 << 29)
    jz .no_long_mode

    mov eax, cr4
    or  eax, (1 << 5) | (1 << 9) | (1 << 10)
    mov cr4, eax

    mov eax, cr0
    and eax, ~(1 << 2)
    and eax, ~(1 << 3)
    or  eax,  (1 << 1)
    mov cr0, eax

    push edi
    push esi

    mov edi, pml4_table
    mov ecx, (6 * 4096) / 4
    xor eax, eax
    rep stosd

    mov eax, pdpt_table
    or  eax, 0x3
    mov [pml4_table], eax

    mov eax, pd_table0
    or  eax, 0x3
    mov [pdpt_table + 0], eax

    mov eax, pd_table1
    or  eax, 0x3
    mov [pdpt_table + 8], eax

    mov eax, pd_table2
    or  eax, 0x3
    mov [pdpt_table + 16], eax

    mov eax, pd_table3
    or  eax, 0x3
    mov [pdpt_table + 24], eax

    mov edi, pd_table0
    mov eax, 0x83
    mov ecx, 512
.fill_pd0:
    mov [edi], eax
    add edi, 8
    add eax, 0x200000
    loop .fill_pd0

    mov edi, pd_table1
    mov eax, 0x40000083
    mov ecx, 512
.fill_pd1:
    mov [edi], eax
    add edi, 8
    add eax, 0x200000
    loop .fill_pd1

    mov edi, pd_table2
    mov eax, 0x80000083
    mov ecx, 512
.fill_pd2:
    mov [edi], eax
    add edi, 8
    add eax, 0x200000
    loop .fill_pd2

    mov edi, pd_table3
    mov eax, 0xC0000083
    mov ecx, 512
.fill_pd3:
    mov [edi], eax
    add edi, 8
    add eax, 0x200000
    loop .fill_pd3

    pop esi
    pop edi

    mov eax, pml4_table
    mov cr3, eax

    mov ecx, 0xC0000080
    rdmsr
    or  eax, (1 << 8)
    wrmsr

    mov eax, cr0
    or  eax, (1 << 31) | (1 << 0)
    mov cr0, eax

    lgdt [gdt64_ptr]
    jmp  0x08:.long_mode_entry

.no_cpuid:
.no_long_mode:
    hlt
    jmp .no_long_mode

bits 64
.long_mode_entry:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    mov rsp, stack_top

    mov edi, edi
    mov esi, esi

    extern kmain
    call kmain

.halt:
    hlt
    jmp .halt

section .rodata
align 16
gdt64:
    dq 0x0000000000000000
    dq 0x00AF9A000000FFFF
    dq 0x00CF92000000FFFF
gdt64_end:

gdt64_ptr:
    dw (gdt64_end - gdt64 - 1)
    dq gdt64

section .bss
align 4096
pml4_table: resb 4096
pdpt_table:  resb 4096
pd_table0:   resb 4096
pd_table1:   resb 4096
pd_table2:   resb 4096
pd_table3:   resb 4096

section .kstack nobits align=16
stack_bottom: resb 65536
stack_top:
