#include "idt.h"
#include "serial.h"
#include <stdint.h>

typedef struct __attribute__((packed)) {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  ist;
    uint8_t  type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t reserved;
} idt_entry_t;

typedef struct __attribute__((packed)) {
    uint16_t limit;
    uint64_t base;
} idt_ptr_t;

typedef struct __attribute__((packed)) {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rbp, rdi, rsi, rdx, rcx, rbx, rax;
    uint64_t vector, error_code;
    uint64_t rip, cs, rflags, user_rsp, ss;
} isr_regs_t;

#define IDT_ENTRIES          256
#define IDT_CODE_SELECTOR    0x08
#define IDT_GATE_INTERRUPT64 0x8E

static idt_entry_t idt[IDT_ENTRIES];
static idt_ptr_t   idt_ptr;

extern void isr0(void);  extern void isr1(void);  extern void isr2(void);  extern void isr3(void);
extern void isr4(void);  extern void isr5(void);  extern void isr6(void);  extern void isr7(void);
extern void isr8(void);  extern void isr9(void);  extern void isr10(void); extern void isr11(void);
extern void isr12(void); extern void isr13(void); extern void isr14(void); extern void isr15(void);
extern void isr16(void); extern void isr17(void); extern void isr18(void); extern void isr19(void);
extern void isr20(void); extern void isr21(void); extern void isr22(void); extern void isr23(void);
extern void isr24(void); extern void isr25(void); extern void isr26(void); extern void isr27(void);
extern void isr28(void); extern void isr29(void); extern void isr30(void); extern void isr31(void);

static const char *const exception_names[32] = {
    "Divide Error", "Debug", "NMI", "Breakpoint",
    "Overflow", "BOUND Range Exceeded", "Invalid Opcode", "Device Not Available",
    "Double Fault", "Coprocessor Segment Overrun", "Invalid TSS", "Segment Not Present",
    "Stack-Segment Fault", "General Protection Fault", "Page Fault", "Reserved",
    "x87 FPU Error", "Alignment Check", "Machine Check", "SIMD Floating-Point",
    "Virtualization", "Control Protection", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved",
    "Reserved", "Reserved", "Reserved", "Reserved"
};

static void idt_set_gate(int vector, void (*handler)(void)) {
    uint64_t addr = (uint64_t)handler;
    idt[vector].offset_low  = (uint16_t)(addr & 0xFFFF);
    idt[vector].selector    = IDT_CODE_SELECTOR;
    idt[vector].ist         = 0;
    idt[vector].type_attr   = IDT_GATE_INTERRUPT64;
    idt[vector].offset_mid  = (uint16_t)((addr >> 16) & 0xFFFF);
    idt[vector].offset_high = (uint32_t)(addr >> 32);
    idt[vector].reserved    = 0;
}

static inline uint64_t read_cr2(void) {
    uint64_t value;
    __asm__ volatile ("mov %%cr2, %0" : "=r"(value));
    return value;
}

void isr_handler(isr_regs_t *regs) {
    uint32_t vector = (uint32_t)regs->vector;
    const char *name = vector < 32 ? exception_names[vector] : "Unknown";

    serial_puts("\n[FAULT] vector=");
    serial_print_uint(vector);
    serial_puts(" (");
    serial_puts(name);
    serial_puts(") error=");
    serial_print_hex(regs->error_code);
    serial_puts(" rip=");
    serial_print_hex(regs->rip);

    if (vector == 14) {
        serial_puts(" cr2=");
        serial_print_hex(read_cr2());
    }

    serial_puts("\n[FAULT] halting\n");

    for (;;) __asm__ volatile ("cli; hlt");
}

void idt_init(void) {
    idt_set_gate(0,  isr0);  idt_set_gate(1,  isr1);  idt_set_gate(2,  isr2);  idt_set_gate(3,  isr3);
    idt_set_gate(4,  isr4);  idt_set_gate(5,  isr5);  idt_set_gate(6,  isr6);  idt_set_gate(7,  isr7);
    idt_set_gate(8,  isr8);  idt_set_gate(9,  isr9);  idt_set_gate(10, isr10); idt_set_gate(11, isr11);
    idt_set_gate(12, isr12); idt_set_gate(13, isr13); idt_set_gate(14, isr14); idt_set_gate(15, isr15);
    idt_set_gate(16, isr16); idt_set_gate(17, isr17); idt_set_gate(18, isr18); idt_set_gate(19, isr19);
    idt_set_gate(20, isr20); idt_set_gate(21, isr21); idt_set_gate(22, isr22); idt_set_gate(23, isr23);
    idt_set_gate(24, isr24); idt_set_gate(25, isr25); idt_set_gate(26, isr26); idt_set_gate(27, isr27);
    idt_set_gate(28, isr28); idt_set_gate(29, isr29); idt_set_gate(30, isr30); idt_set_gate(31, isr31);

    idt_ptr.limit = sizeof(idt) - 1;
    idt_ptr.base  = (uint64_t)idt;

    __asm__ volatile ("lidt %0" : : "m"(idt_ptr));
}
