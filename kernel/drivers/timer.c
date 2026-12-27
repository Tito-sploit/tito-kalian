#include "kernel.h"

#define PIT_CH0      0x40
#define PIT_CMD      0x43
#define PIT_BASE_HZ  1193182u

static volatile uint64_t g_ticks = 0;

/* Program PIT channel 0 as a square-wave generator at the requested frequency. */
void pit_init(uint32_t hz) {
    if (hz < 19) {
        hz = 19;                       /* lowest rate the 16-bit divisor allows */
    }
    uint32_t divisor = PIT_BASE_HZ / hz;
    outb(PIT_CMD, 0x36);               /* channel 0, low/high byte, mode 3, binary */
    outb(PIT_CH0, (uint8_t)(divisor & 0xFF));
    outb(PIT_CH0, (uint8_t)((divisor >> 8) & 0xFF));
}

void timer_irq(void) {
    g_ticks++;
}

uint64_t os_ticks(void) {
    return g_ticks;
}

/* Must be called with interrupts enabled (the kernel enables them before upper_main). */
void os_sleep_ms(uint32_t ms) {
    uint64_t target = os_ticks() + ((uint64_t)ms + 9) / 10;   /* 100 ticks per second */
    while (os_ticks() < target) {
        __asm__ volatile ("sti; hlt");
    }
}
