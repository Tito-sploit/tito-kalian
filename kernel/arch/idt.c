#include "kernel.h"

#define IDT_SIZE     256
#define IRQ_BASE     32
#define KERNEL_CS    0x08
#define GATE_INTR    0x8E      /* present, DPL 0, 64-bit interrupt gate */

struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  ist;
    uint8_t  type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t reserved;
} __attribute__((packed));

struct idt_pointer {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

static struct idt_entry idt[IDT_SIZE];
extern uint64_t isr_stub_table[IDT_SIZE];

static const char *const exception_names[32] = {
    [0]  = "Divide Error",
    [1]  = "Debug",
    [2]  = "Non-Maskable Interrupt",
    [3]  = "Breakpoint",
    [4]  = "Overflow",
    [5]  = "Bound Range Exceeded",
    [6]  = "Invalid Opcode",
    [7]  = "Device Not Available",
    [8]  = "Double Fault",
    [9]  = "Coprocessor Segment Overrun",
    [10] = "Invalid TSS",
    [11] = "Segment Not Present",
    [12] = "Stack-Segment Fault",
    [13] = "General Protection Fault",
    [14] = "Page Fault",
    [16] = "x87 Floating-Point Error",
    [17] = "Alignment Check",
    [18] = "Machine Check",
    [19] = "SIMD Floating-Point Exception",
    [20] = "Virtualization Exception",
    [21] = "Control Protection Exception",
    [28] = "Hypervisor Injection Exception",
    [29] = "VMM Communication Exception",
    [30] = "Security Exception",
};

static void idt_set_gate(int vector, uint64_t handler) {
    idt[vector].offset_low  = (uint16_t)(handler & 0xFFFF);
    idt[vector].selector    = KERNEL_CS;
    idt[vector].ist         = 0;
    idt[vector].type_attr   = GATE_INTR;
    idt[vector].offset_mid  = (uint16_t)((handler >> 16) & 0xFFFF);
    idt[vector].offset_high = (uint32_t)(handler >> 32);
    idt[vector].reserved    = 0;
}

void idt_init(void) {
    for (int i = 0; i < IDT_SIZE; i++) {
        idt_set_gate(i, isr_stub_table[i]);
    }
    struct idt_pointer ptr = {
        .limit = (uint16_t)(sizeof(idt) - 1),
        .base  = (uint64_t)(uintptr_t)idt,
    };
    __asm__ volatile ("lidt %0" : : "m"(ptr));
}

static void dump_value(const char *label, uint64_t value) {
    char line[80];
    size_t p = 0;
    p = k_append(line, p, sizeof line, "  ");
    p = k_append(line, p, sizeof line, label);
    p = k_append(line, p, sizeof line, " = ");
    p = k_append_hex64(line, p, sizeof line, value);
    p = k_append(line, p, sizeof line, "\n");
    os_puts(line);
}

/* Prints the page-fault error code bits in plain words. */
static void dump_page_fault(uint64_t code) {
    os_puts("  cause: ");
    os_puts((code & 0x1) ? "protection violation" : "page not present");
    os_puts(", ");
    os_puts((code & 0x2) ? "write" : "read");
    os_puts(", ");
    os_puts((code & 0x4) ? "user mode" : "kernel mode");
    os_puts((code & 0x8) ? ", reserved bit set" : "");
    os_puts((code & 0x10) ? ", instruction fetch\n" : ", data access\n");
}

static void exception_panic(const struct trap_frame *f) {
    const char *name = (f->vector < 32 && exception_names[f->vector])
                           ? exception_names[f->vector]
                           : "Reserved";

    os_set_color(14, 0);
    os_puts("\n--- register dump ---\n");
    os_set_color(15, 0);

    dump_value("vector", f->vector);
    dump_value("error ", f->error_code);
    dump_value("RIP   ", f->rip);
    dump_value("RSP   ", f->rsp);
    dump_value("RFLAGS", f->rflags);
    dump_value("CS    ", f->cs);
    dump_value("SS    ", f->ss);

    if (f->vector == 14) {
        uint64_t cr2;
        __asm__ volatile ("movq %%cr2, %0" : "=r"(cr2));
        dump_value("CR2   ", cr2);
        dump_page_fault(f->error_code);
    }

    dump_value("RAX   ", f->rax);
    dump_value("RBX   ", f->rbx);
    dump_value("RCX   ", f->rcx);
    dump_value("RDX   ", f->rdx);
    dump_value("RSI   ", f->rsi);
    dump_value("RDI   ", f->rdi);
    dump_value("RBP   ", f->rbp);
    dump_value("R8    ", f->r8);
    dump_value("R9    ", f->r9);
    dump_value("R10   ", f->r10);
    dump_value("R11   ", f->r11);
    dump_value("R12   ", f->r12);
    dump_value("R13   ", f->r13);
    dump_value("R14   ", f->r14);
    dump_value("R15   ", f->r15);

    char msg[96];
    size_t p = 0;
    p = k_append(msg, p, sizeof msg, "CPU exception ");
    p = k_append_dec(msg, p, sizeof msg, f->vector);
    p = k_append(msg, p, sizeof msg, " (");
    p = k_append(msg, p, sizeof msg, name);
    p = k_append(msg, p, sizeof msg, ") at RIP ");
    p = k_append_hex64(msg, p, sizeof msg, f->rip);
    os_panic(msg);
}

void isr_dispatch(struct trap_frame *f) {
    uint64_t v = f->vector;

    if (v < 32) {
        exception_panic(f);
    }

    if (v >= IRQ_BASE && v < IRQ_BASE + 16) {
        uint8_t irq = (uint8_t)(v - IRQ_BASE);

        if (pic_is_spurious(irq)) {
            if (irq == 15) {
                pic_send_eoi(2);     /* spurious slave: only the master needs EOI */
            }
            return;
        }
        if (irq == 0) {
            timer_irq();
        } else if (irq == 1) {
            keyboard_irq();
        }
        pic_send_eoi(irq);
        return;
    }

    char msg[64];
    size_t p = 0;
    p = k_append(msg, p, sizeof msg, "unexpected interrupt vector ");
    p = k_append_dec(msg, p, sizeof msg, v);
    os_panic(msg);
}
