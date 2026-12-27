#include "kernel.h"

#pragma weak upper_main

void kmain(uint64_t mb2_info) {
    serial_init();
    os_clear();

    os_set_color(11, 0);
    os_puts("AEGIS kernel 0.3\n");
    os_set_color(7, 0);
    os_log("[boot] long mode active, kernel entered");

    boot_info_init(mb2_info);
    os_puts("Bootloader : ");
    os_puts(boot_loader_name() ? boot_loader_name() : "unknown");
    os_puts("\n");
    os_puts("Cmdline    : ");
    os_puts((boot_cmdline() && boot_cmdline()[0]) ? boot_cmdline() : "(none)");
    os_puts("\n");
    os_log("[boot] Multiboot2 information parsed");

    mem_init();
    {
        char line[96];
        size_t p = 0;
        p = k_append(line, p, sizeof line, "[boot] heap ready: ");
        p = k_append_dec(line, p, sizeof line, os_mem_total() / 1024);
        p = k_append(line, p, sizeof line, " KB");
        os_log(line);
    }

    idt_init();
    pic_init();
    pit_init(100);
    keyboard_init();
    ata_init();
    os_log("[boot] IDT loaded, PIC remapped, PIT at 100 Hz, keyboard and disk ready");

    __asm__ volatile ("sti");
    os_log("[boot] interrupts enabled");

    if (!upper_main) {
        os_set_color(14, 0);
        os_puts("Upper layer (userspace) is not linked. Kernel halted.\n");
        os_log("[boot] upper layer missing, halting");
        cpu_halt_forever();
    }

    os_log("[boot] handing control to upper layer");
    upper_main();
    os_panic("upper_main returned to the kernel");
}
