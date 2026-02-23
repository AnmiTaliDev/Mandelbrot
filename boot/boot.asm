; Author:  AnmiTaliDev <anmitalidev@nuros.org>
; License: The Unlicense (https://unlicense.org)
; Project: Mandelbrot Bare-Metal x86_64
;
; boot.asm — Multiboot2 header + GDT setup + long mode entry
; Loaded by Limine (multiboot2 protocol), transitions from 32-bit protected
; mode to 64-bit long mode, then calls kmain() in C.

bits 32                         ; Limine drops us here in 32-bit protected mode

; ─────────────────────────────────────────────────────────────
; Multiboot2 header constants
; ─────────────────────────────────────────────────────────────
MULTIBOOT2_MAGIC        equ 0xE85250D6
MULTIBOOT2_ARCH_I386    equ 0           ; protected mode i386
MULTIBOOT2_HEADER_LEN   equ (mb2_header_end - mb2_header_start)
MULTIBOOT2_CHECKSUM     equ -(MULTIBOOT2_MAGIC + MULTIBOOT2_ARCH_I386 + MULTIBOOT2_HEADER_LEN)

; Framebuffer tag type
MB2_TAG_FRAMEBUFFER     equ 5
MB2_TAG_END             equ 0

; ─────────────────────────────────────────────────────────────
; Multiboot2 header — must be in first 32KB of the image,
; 8-byte aligned. Limine reads this to know what we need.
; ─────────────────────────────────────────────────────────────
section .boot
align 8
mb2_header_start:
    dd MULTIBOOT2_MAGIC         ; magic number
    dd MULTIBOOT2_ARCH_I386     ; architecture (32-bit protected mode)
    dd MULTIBOOT2_HEADER_LEN    ; total header length
    dd MULTIBOOT2_CHECKSUM      ; checksum: magic+arch+len+checksum == 0

; --- Framebuffer request tag ---
; Ask Limine to set up a linear framebuffer for us.
align 8
mb2_tag_fb_start:
    dw MB2_TAG_FRAMEBUFFER      ; type = 5
    dw 1                        ; flags (1 = optional, don't fail if mode unavailable)
    dd (mb2_tag_fb_end - mb2_tag_fb_start)  ; size
    dd 1024                     ; preferred width  (fallback: 800)
    dd 768                      ; preferred height (fallback: 600)
    dd 32                       ; preferred depth  (32 bpp XRGB)
mb2_tag_fb_end:

; --- End tag --- (required, terminates the tag list)
align 8
mb2_tag_end_start:
    dw MB2_TAG_END              ; type = 0
    dw 0                        ; flags
    dd 8                        ; size (minimum)
mb2_tag_end_end:

mb2_header_end:

; ─────────────────────────────────────────────────────────────
; Entry point — Limine jumps here with:
;   EAX = 0x36D76289  (Multiboot2 magic)
;   EBX = physical address of Multiboot2 info structure
; We are still in 32-bit protected mode with Limine's GDT.
; ─────────────────────────────────────────────────────────────
section .text
global _start
_start:
    ; Disable interrupts — we don't have an IDT yet
    cli

    ; Save multiboot2 info pointer (EBX) before we clobber registers.
    ; We'll pass it to kmain() later via RDI (System V AMD64 ABI).
    mov edi, ebx                ; arg1 = multiboot info ptr (32-bit addr)
    mov esi, eax                ; arg2 = multiboot magic

    ; Set up a temporary stack (defined in .bss below)
    mov esp, stack_top

    ; ── Step 1: Check CPUID support ──────────────────────────
    ; If we can flip bit 21 of EFLAGS, CPUID is available.
    pushfd
    pop eax
    mov ecx, eax
    xor eax, (1 << 21)         ; flip ID bit
    push eax
    popfd
    pushfd
    pop eax
    xor eax, ecx               ; if bit 21 changed, CPUID works
    test eax, (1 << 21)
    jz .no_cpuid

    ; ── Step 2: Check long mode (x86_64) support ─────────────
    ; Use CPUID extended function 0x80000001, check bit 29 (LM bit).
    mov eax, 0x80000000
    cpuid
    cmp eax, 0x80000001
    jb .no_long_mode

    mov eax, 0x80000001
    cpuid
    test edx, (1 << 29)        ; LM bit in EDX
    jz .no_long_mode

    ; ── Step 3: Enable PAE + SSE2 in CR4 ─────────────────────
    ; CR4.PAE     (bit 5)  — required for long mode paging
    ; CR4.OSFXSR  (bit 9)  — OS supports FXSAVE/FXRSTOR (enables SSE)
    ; CR4.OSXMMEXCPT (bit 10) — OS handles SSE exceptions (#XF)
    ; Without bits 9+10, any XMM/SSE2 instruction faults with #UD.
    mov eax, cr4
    or  eax, (1 << 5) | (1 << 9) | (1 << 10)
    mov cr4, eax

    ; Also clear EM and set MP in CR0 to allow FPU/SSE instructions.
    ; CR0.EM (bit 2) — if set, FPU instructions trap; must be 0 for SSE.
    ; CR0.MP (bit 1) — monitor coprocessor; set for SSE.
    ; CR0.TS (bit 3) — task switch flag; clear to avoid #NM on SSE.
    mov eax, cr0
    and eax, ~(1 << 2)         ; clear EM
    and eax, ~(1 << 3)         ; clear TS
    or  eax,  (1 << 1)         ; set MP
    mov cr0, eax

    ; ── Step 4: Build a 4-level page table (identity map 0–4GB) ─
    ; We need to cover:
    ;   0x00000000 – 0x40000000  kernel + RAM (first 1GB)
    ;   0xFD000000              VESA framebuffer (near 4GB)
    ;
    ; Strategy: use 4 PD tables, one per PDPT entry, each covering 1GB
    ; with 512 × 2MB huge pages. 4 PDs × 512 entries = 4GB total.
    ; PML4[0] → PDPT → PDPT[0..3] → pd_table0..3
    ;
    ; IMPORTANT: EDI holds the MB2 info ptr (saved from EBX at entry).
    ; Save it on the stack before we clobber EDI with rep stosd.
    push edi                   ; save MB2 info ptr (stack is live now)
    push esi                   ; save MB2 magic

    ; Zero out all page tables (PML4 + PDPT + 4×PD = 6 pages)
    mov edi, pml4_table
    mov ecx, (6 * 4096) / 4   ; 6 pages × 1024 dwords
    xor eax, eax
    rep stosd

    ; PML4[0] → PDPT  (present | writable)
    mov eax, pdpt_table
    or  eax, 0x3               ; P | RW
    mov [pml4_table], eax

    ; PDPT[0] → pd_table0  (covers 0x00000000 – 0x40000000)
    mov eax, pd_table0
    or  eax, 0x3
    mov [pdpt_table + 0], eax

    ; PDPT[1] → pd_table1  (covers 0x40000000 – 0x80000000)
    mov eax, pd_table1
    or  eax, 0x3
    mov [pdpt_table + 8], eax

    ; PDPT[2] → pd_table2  (covers 0x80000000 – 0xC0000000)
    mov eax, pd_table2
    or  eax, 0x3
    mov [pdpt_table + 16], eax

    ; PDPT[3] → pd_table3  (covers 0xC0000000 – 0x100000000)
    ; This range includes 0xFD000000 (VESA framebuffer)
    mov eax, pd_table3
    or  eax, 0x3
    mov [pdpt_table + 24], eax

    ; Fill all 4 PD tables with 2MB huge pages (identity map)
    ; pd_table0: physical 0x00000000 – 0x40000000
    mov edi, pd_table0
    mov eax, 0x83              ; P | RW | PS (2MB huge page), base=0
    mov ecx, 512
.fill_pd0:
    mov [edi], eax
    add edi, 8
    add eax, 0x200000          ; next 2MB physical address
    loop .fill_pd0

    ; pd_table1: physical 0x40000000 – 0x80000000
    mov edi, pd_table1
    mov eax, 0x40000083        ; start at 1GB physical
    mov ecx, 512
.fill_pd1:
    mov [edi], eax
    add edi, 8
    add eax, 0x200000
    loop .fill_pd1

    ; pd_table2: physical 0x80000000 – 0xC0000000
    mov edi, pd_table2
    mov eax, 0x80000083        ; start at 2GB physical
    mov ecx, 512
.fill_pd2:
    mov [edi], eax
    add edi, 8
    add eax, 0x200000
    loop .fill_pd2

    ; pd_table3: physical 0xC0000000 – 0x100000000
    ; Covers 0xFD000000 (VESA framebuffer near top of 4GB)
    mov edi, pd_table3
    mov eax, 0xC0000083        ; start at 3GB physical
    mov ecx, 512
.fill_pd3:
    mov [edi], eax
    add edi, 8
    add eax, 0x200000
    loop .fill_pd3

    pop esi                    ; restore MB2 magic → ESI
    pop edi                    ; restore MB2 info ptr → EDI

    ; ── Step 5: Load PML4 into CR3 ───────────────────────────
    mov eax, pml4_table
    mov cr3, eax

    ; ── Step 6: Enable long mode via EFER MSR ────────────────
    mov ecx, 0xC0000080        ; EFER MSR index
    rdmsr
    or  eax, (1 << 8)          ; EFER.LME = 1 (Long Mode Enable)
    wrmsr

    ; ── Step 7: Enable paging + protected mode in CR0 ────────
    mov eax, cr0
    or  eax, (1 << 31) | (1 << 0)  ; PG | PE
    mov cr0, eax

    ; ── Step 8: Far-jump to 64-bit code segment ──────────────
    ; This officially enters long mode. We load our own GDT here
    ; so we control the descriptor layout precisely.
    lgdt [gdt64_ptr]
    jmp  0x08:.long_mode_entry ; CS = GDT selector 0x08 (64-bit code)

; ── Error stubs (hang forever) ────────────────────────────────
.no_cpuid:
.no_long_mode:
    hlt
    jmp .no_long_mode

; ─────────────────────────────────────────────────────────────
; 64-bit long mode entry
; ─────────────────────────────────────────────────────────────
bits 64
.long_mode_entry:
    ; Load 64-bit data segments (selector 0x10)
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    ; Set up 64-bit stack (same stack_top, now fully 64-bit)
    mov rsp, stack_top

    ; Zero-extend the 32-bit multiboot pointers saved in EDI/ESI
    ; into 64-bit registers for the System V AMD64 ABI:
    ;   rdi = multiboot2 info pointer (first argument)
    ;   rsi = multiboot2 magic        (second argument)
    mov edi, edi               ; zero-extend to RDI
    mov esi, esi               ; zero-extend to RSI

    ; Call the C kernel entry point
    extern kmain
    call kmain

    ; If kmain returns (it shouldn't), halt forever
.halt:
    hlt
    jmp .halt

; ─────────────────────────────────────────────────────────────
; GDT — Global Descriptor Table for 64-bit long mode
; ─────────────────────────────────────────────────────────────
section .rodata
align 16
gdt64:
    dq 0x0000000000000000      ; Entry 0: Null descriptor
    dq 0x00AF9A000000FFFF      ; Entry 1 (0x08): 64-bit code segment
    dq 0x00CF92000000FFFF      ; Entry 2 (0x10): 64-bit data segment
gdt64_end:

gdt64_ptr:
    dw (gdt64_end - gdt64 - 1) ; limit (size - 1)
    dq gdt64                   ; base address

; ─────────────────────────────────────────────────────────────
; BSS — page tables + stack
; ─────────────────────────────────────────────────────────────
section .bss
align 4096
pml4_table: resb 4096
pdpt_table:  resb 4096
pd_table0:   resb 4096
pd_table1:   resb 4096
pd_table2:   resb 4096
pd_table3:   resb 4096

section .kstack
align 16
stack_bottom: resb 65536       ; 64KB kernel stack
stack_top:
