#include "kernel.h"

#define COM1 0x3F8

static int serial_ready = 0;

void serial_init(void) {
    outb(COM1 + 1, 0x00);      /* disable UART interrupts          */
    outb(COM1 + 3, 0x80);      /* enable DLAB to set baud divisor  */
    outb(COM1 + 0, 0x01);      /* divisor 1 -> 115200 baud         */
    outb(COM1 + 1, 0x00);
    outb(COM1 + 3, 0x03);      /* 8 data bits, no parity, 1 stop   */
    outb(COM1 + 2, 0xC7);      /* enable and clear FIFO            */
    outb(COM1 + 4, 0x0B);      /* DTR, RTS, OUT2                   */
    serial_ready = 1;
}

void serial_write_char(char c) {
    if (!serial_ready) {
        return;
    }
    if (c == '\n') {
        serial_write_char('\r');
    }
    while ((inb(COM1 + 5) & 0x20) == 0) {
        /* wait until the transmit holding register is empty */
    }
    outb(COM1, (uint8_t)c);
}

void serial_write_string(const char *s) {
    while (*s) {
        serial_write_char(*s++);
    }
}

void os_log(const char *msg) {
    serial_write_string(msg);
    serial_write_char('\n');
}
