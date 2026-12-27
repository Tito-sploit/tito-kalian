#include "kernel.h"

#define PIC1_CMD   0x20
#define PIC1_DATA  0x21
#define PIC2_CMD   0xA0
#define PIC2_DATA  0xA1
#define PIC_EOI    0x20

static void io_wait(void) {
    outb(0x80, 0);
}

/* Remap IRQ0-7 to vectors 32-39 and IRQ8-15 to 40-47, then unmask timer and keyboard. */
void pic_init(void) {
    outb(PIC1_CMD, 0x11); io_wait();   /* ICW1: start initialisation, ICW4 follows */
    outb(PIC2_CMD, 0x11); io_wait();
    outb(PIC1_DATA, 0x20); io_wait();  /* ICW2: master vector offset 32 */
    outb(PIC2_DATA, 0x28); io_wait();  /* ICW2: slave vector offset 40  */
    outb(PIC1_DATA, 0x04); io_wait();  /* ICW3: slave attached to IRQ2  */
    outb(PIC2_DATA, 0x02); io_wait();  /* ICW3: slave cascade identity  */
    outb(PIC1_DATA, 0x01); io_wait();  /* ICW4: 8086 mode               */
    outb(PIC2_DATA, 0x01); io_wait();
    outb(PIC1_DATA, 0xFC);             /* unmask IRQ0 (timer), IRQ1 (keyboard) */
    outb(PIC2_DATA, 0xFF);             /* mask every slave IRQ                 */
}

void pic_send_eoi(uint8_t irq) {
    if (irq >= 8) {
        outb(PIC2_CMD, PIC_EOI);
    }
    outb(PIC1_CMD, PIC_EOI);
}

/* Detects spurious IRQ7 (master) and IRQ15 (slave) using the in-service register. */
int pic_is_spurious(uint8_t irq) {
    if (irq == 7) {
        outb(PIC1_CMD, 0x0B);
        return (inb(PIC1_CMD) & 0x80) == 0;
    }
    if (irq == 15) {
        outb(PIC2_CMD, 0x0B);
        return (inb(PIC2_CMD) & 0x80) == 0;
    }
    return 0;
}
