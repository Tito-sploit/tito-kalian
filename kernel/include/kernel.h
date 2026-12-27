#ifndef AEGIS_KERNEL_H
#define AEGIS_KERNEL_H

#include <stdint.h>
#include <stddef.h>
#include "os_api.h"

/* ---------- port I/O ---------- */
static inline void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static inline void outw(uint16_t port, uint16_t value) {
    __asm__ volatile ("outw %0, %1" : : "a"(value), "Nd"(port));
}

static inline uint16_t inw(uint16_t port) {
    uint16_t value;
    __asm__ volatile ("inw %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

/* ---------- CPU state ---------- */
static inline void cpu_halt_forever(void) {
    for (;;) {
        __asm__ volatile ("cli; hlt");
    }
}

static inline uint64_t irq_save(void) {
    uint64_t flags;
    __asm__ volatile ("pushfq; popq %0; cli" : "=r"(flags) : : "memory");
    return flags;
}

static inline void irq_restore(uint64_t flags) {
    if (flags & (1ull << 9)) {
        __asm__ volatile ("sti" : : : "memory");
    }
}

/* Register frame pushed by the interrupt entry stubs in kernel/arch/isr.S. */
struct trap_frame {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rbp, rdi, rsi, rdx, rcx, rbx, rax;
    uint64_t vector;
    uint64_t error_code;
    uint64_t rip, cs, rflags, rsp, ss;
};

/* ---------- serial (COM1) ---------- */
void serial_init(void);
void serial_write_char(char c);
void serial_write_string(const char *s);

/* ---------- Multiboot2 boot information ---------- */
void boot_info_init(uint64_t info_addr);
const char *boot_loader_name(void);
const char *boot_cmdline(void);
const void *boot_find_tag(uint32_t type);
uint64_t boot_info_end(void);

/* ---------- interrupts, PIC, PIT ---------- */
void idt_init(void);
void isr_dispatch(struct trap_frame *frame);
void pic_init(void);
void pic_send_eoi(uint8_t irq);
int  pic_is_spurious(uint8_t irq);
void pit_init(uint32_t hz);
void timer_irq(void);

/* ---------- PS/2 keyboard ---------- */
void keyboard_init(void);
void keyboard_irq(void);

/* ---------- memory and disk ---------- */
void mem_init(void);
void ata_init(void);

/* ---------- freestanding string routines ---------- */
void *memset(void *dst, int value, size_t n);
void *memcpy(void *dst, const void *src, size_t n);
void *memmove(void *dst, const void *src, size_t n);
int   memcmp(const void *a, const void *b, size_t n);
size_t k_strlen(const char *s);
size_t k_append(char *dst, size_t pos, size_t cap, const char *src);
size_t k_append_dec(char *dst, size_t pos, size_t cap, uint64_t value);
size_t k_append_hex64(char *dst, size_t pos, size_t cap, uint64_t value);

#endif
