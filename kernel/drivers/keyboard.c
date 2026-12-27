#include "kernel.h"

#define KB_DATA     0x60
#define KB_STATUS   0x64      /* read: status register, write: command register */
#define RB_SIZE     256u      /* ring buffer size, must be a power of two */

/* Scan code set 1 (make codes) to ASCII for codes 0x00-0x39. */
static const char plain_map[0x3A] = {
    [0x01] = 0x1B, [0x02] = '1',  [0x03] = '2',  [0x04] = '3',  [0x05] = '4',
    [0x06] = '5',  [0x07] = '6',  [0x08] = '7',  [0x09] = '8',  [0x0A] = '9',
    [0x0B] = '0',  [0x0C] = '-',  [0x0D] = '=',  [0x0E] = 0x08, [0x0F] = '\t',
    [0x10] = 'q',  [0x11] = 'w',  [0x12] = 'e',  [0x13] = 'r',  [0x14] = 't',
    [0x15] = 'y',  [0x16] = 'u',  [0x17] = 'i',  [0x18] = 'o',  [0x19] = 'p',
    [0x1A] = '[',  [0x1B] = ']',  [0x1C] = '\n',
    [0x1E] = 'a',  [0x1F] = 's',  [0x20] = 'd',  [0x21] = 'f',  [0x22] = 'g',
    [0x23] = 'h',  [0x24] = 'j',  [0x25] = 'k',  [0x26] = 'l',  [0x27] = ';',
    [0x28] = '\'', [0x29] = '`',  [0x2B] = '\\',
    [0x2C] = 'z',  [0x2D] = 'x',  [0x2E] = 'c',  [0x2F] = 'v',  [0x30] = 'b',
    [0x31] = 'n',  [0x32] = 'm',  [0x33] = ',',  [0x34] = '.',  [0x35] = '/',
    [0x37] = '*',  [0x39] = ' ',
};

/* Shifted symbols for the same make codes (0 = keep plain character). */
static const char shift_map[0x3A] = {
    [0x02] = '!', [0x03] = '@', [0x04] = '#', [0x05] = '$', [0x06] = '%',
    [0x07] = '^', [0x08] = '&', [0x09] = '*', [0x0A] = '(', [0x0B] = ')',
    [0x0C] = '_', [0x0D] = '+', [0x1A] = '{', [0x1B] = '}', [0x27] = ':',
    [0x28] = '"', [0x29] = '~', [0x2B] = '|', [0x33] = '<', [0x34] = '>',
    [0x35] = '?',
};

static volatile int rb[RB_SIZE];
static volatile uint32_t rb_head = 0;   /* written by the IRQ handler */
static volatile uint32_t rb_tail = 0;   /* read by os_getc            */

static int shift_down = 0;
static int ctrl_down  = 0;
static int caps_on    = 0;
static int num_on     = 1;     /* NumLock is on by default */
static int extended   = 0;     /* previous byte was 0xE0   */
static int pause_skip = 0;     /* bytes left in an E1 (Pause) sequence */

static void rb_push(int key) {
    uint32_t next = (rb_head + 1) & (RB_SIZE - 1);
    if (next == rb_tail) {
        return;                /* buffer full: drop the key */
    }
    rb[rb_head] = key;
    rb_head = next;
}

/* Caller must hold interrupts disabled. */
static int rb_pop(int *out) {
    if (rb_tail == rb_head) {
        return 0;
    }
    *out = rb[rb_tail];
    rb_tail = (rb_tail + 1) & (RB_SIZE - 1);
    return 1;
}

/* Output for keypad keys: digits when NumLock is on, navigation when off. 0 = no output. */
static int keypad_key(uint8_t make) {
    switch (make) {
    case 0x47: return num_on ? '7' : 0;
    case 0x48: return num_on ? '8' : KEY_UP;
    case 0x49: return num_on ? '9' : 0;
    case 0x4A: return '-';
    case 0x4B: return num_on ? '4' : KEY_LEFT;
    case 0x4C: return num_on ? '5' : 0;
    case 0x4D: return num_on ? '6' : KEY_RIGHT;
    case 0x4E: return '+';
    case 0x4F: return num_on ? '1' : 0;
    case 0x50: return num_on ? '2' : KEY_DOWN;
    case 0x51: return num_on ? '3' : 0;
    case 0x52: return num_on ? '0' : 0;
    case 0x53: return num_on ? '.' : KEY_DELETE;
    default:   return 0;
    }
}

static int translate(uint8_t make) {
    if (make >= sizeof(plain_map)) {
        return 0;
    }
    int c = plain_map[make];
    if (c == 0) {
        return 0;
    }
    if (c >= 'a' && c <= 'z') {
        if (shift_down ^ caps_on) {
            c = c - 'a' + 'A';
        }
    } else if (shift_down && shift_map[make]) {
        c = shift_map[make];
    }
    if (ctrl_down && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) {
        c = ((c | 0x20) - 'a') + 1;   /* Ctrl+A = 1 ... Ctrl+Z = 26 */
    }
    return c;
}

static void handle_plain(uint8_t make, int released) {
    switch (make) {
    case 0x2A:
    case 0x36:
        shift_down = !released;
        return;
    case 0x1D:
        ctrl_down = !released;
        return;
    case 0x38:                         /* Alt: no text output in this layer */
        return;
    case 0x3A:
        if (!released) caps_on = !caps_on;
        return;
    case 0x45:
        if (!released) num_on = !num_on;
        return;
    default:
        break;
    }

    if (released) {
        return;
    }
    if (make >= 0x47 && make <= 0x53) {
        int key = keypad_key(make);
        if (key) {
            rb_push(key);
        }
        return;
    }
    int key = translate(make);
    if (key) {
        rb_push(key);
    }
}

static void handle_extended(uint8_t make, int released) {
    if (make == 0x1D) {                /* right Ctrl */
        ctrl_down = !released;
        return;
    }
    if (released) {
        return;
    }
    switch (make) {
    case 0x1C: rb_push('\n');        return;   /* keypad Enter */
    case 0x35: rb_push('/');         return;   /* keypad '/'   */
    case 0x48: rb_push(KEY_UP);      return;
    case 0x50: rb_push(KEY_DOWN);    return;
    case 0x4B: rb_push(KEY_LEFT);    return;
    case 0x4D: rb_push(KEY_RIGHT);   return;
    case 0x53: rb_push(KEY_DELETE);  return;
    default:   return;                 /* Home, End, PgUp, PgDn, Ins, GUI, menu, etc. */
    }
}

void keyboard_irq(void) {
    uint8_t code = inb(KB_DATA);

    if (pause_skip > 0) {
        pause_skip--;
        return;
    }
    switch (code) {
    case 0xE0:
        extended = 1;
        return;
    case 0xE1:                         /* Pause key sends 6 bytes, the first is E1 */
        pause_skip = 5;
        extended = 0;
        return;
    case 0xFA:                         /* ACK    */
    case 0xFC:                         /* error  */
    case 0xFE:                         /* resend */
    case 0xEE:                         /* echo   */
        return;
    default:
        break;
    }

    int released = (code & 0x80) != 0;
    uint8_t make = code & 0x7F;
    int is_extended = extended;
    extended = 0;

    if (is_extended) {
        handle_extended(make, released);
    } else {
        handle_plain(make, released);
    }
}

static void ps2_wait_input(void) {
    for (uint32_t i = 0; i < 100000; i++) {
        if ((inb(KB_STATUS) & 0x02) == 0) {
            return;
        }
    }
}

static int ps2_wait_output(void) {
    for (uint32_t i = 0; i < 100000; i++) {
        if (inb(KB_STATUS) & 0x01) {
            return 1;
        }
    }
    return 0;
}

static void ps2_flush(void) {
    for (int i = 0; i < 64 && (inb(KB_STATUS) & 0x01); i++) {
        (void)inb(KB_DATA);
    }
}

/* Configure the i8042 controller: port 1 on, IRQ1 on, translation to set 1 on. */
void keyboard_init(void) {
    ps2_wait_input(); outb(KB_STATUS, 0xAD);   /* disable port 1 */
    ps2_wait_input(); outb(KB_STATUS, 0xA7);   /* disable port 2 */
    ps2_flush();

    ps2_wait_input(); outb(KB_STATUS, 0x20);   /* read controller configuration byte */
    if (!ps2_wait_output()) {
        os_log("[boot] PS/2 controller not responding, keyboard disabled");
        return;
    }
    uint8_t cfg = inb(KB_DATA);
    cfg |= 0x01;                               /* IRQ1 enabled                 */
    cfg |= 0x20;                               /* port 2 clock disabled        */
    cfg |= 0x40;                               /* translate to scan code set 1 */
    cfg &= (uint8_t)~0x10;                     /* port 1 clock enabled         */

    ps2_wait_input(); outb(KB_STATUS, 0x60);   /* write controller configuration byte */
    ps2_wait_input(); outb(KB_DATA, cfg);
    ps2_wait_input(); outb(KB_STATUS, 0xAE);   /* enable port 1 */
    ps2_flush();
}

int os_getc(void) {
    for (;;) {
        uint64_t flags = irq_save();
        int key = 0;
        int got = rb_pop(&key);
        irq_restore(flags);
        if (got) {
            return key;
        }
        __asm__ volatile ("sti; hlt");
    }
}

int os_key_ready(void) {
    uint64_t flags = irq_save();
    int ready = (rb_head != rb_tail);
    irq_restore(flags);
    return ready;
}
