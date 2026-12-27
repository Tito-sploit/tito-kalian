#include "os_api.h"

static void put_dec(uint64_t v) {
    char b[24]; int n = 0;
    do { b[n++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (n) os_putc(b[--n]);
}
static void put_hex(uint32_t v) {
    static const char d[] = "0123456789ABCDEF";
    os_puts("0x");
    for (int s = 28; s >= 0; s -= 4) os_putc(d[(v >> s) & 0xF]);
}

void upper_main(void) {
    os_puts("TEST start\n");
    uint64_t t0 = os_ticks();
    os_sleep_ms(1000);
    uint64_t t1 = os_ticks();
    os_puts("TEST sleep1000 ticks="); put_dec(t1 - t0); os_puts("\n");
    for (int n = 0; n < 40; n++) {
        int k = os_getc();
        os_puts("KEY "); put_hex((uint32_t)k); os_puts("\n");
        if (k == 'q') break;
    }
    os_puts("TEST end\n");
    os_shutdown();
}
