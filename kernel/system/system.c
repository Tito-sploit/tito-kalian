#include "kernel.h"

struct idt_pointer {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

void os_panic(const char *msg) {
    __asm__ volatile ("cli");
    os_set_color(15, 4);
    os_puts("\nKERNEL PANIC: ");
    os_puts(msg);
    os_puts("\nSystem halted. Reboot to continue.\n");
    cpu_halt_forever();
}

void os_reboot(void) {
    __asm__ volatile ("cli");
    /* wait for the keyboard controller input buffer to empty */
    for (uint32_t i = 0; i < 0x100000 && (inb(0x64) & 0x02); i++) {
    }
    /* pulse the CPU reset line through the keyboard controller */
    outb(0x64, 0xFE);

    /* fallback: load an empty IDT and trigger a triple fault */
    struct idt_pointer null_idt = { 0, 0 };
    __asm__ volatile ("lidt %0; int3" : : "m"(null_idt));
    cpu_halt_forever();
}

void os_shutdown(void) {
    __asm__ volatile ("cli");
    os_puts("\nShutting down...\n");
    /* ACPI power-off requests for QEMU and Bochs-compatible machines */
    outw(0x604, 0x2000);
    outw(0xB004, 0x2000);
    os_puts("Halted. Power off manually if the machine did not turn off.\n");
    cpu_halt_forever();
}
