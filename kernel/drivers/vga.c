#include "kernel.h"

#define VGA_TEXT ((volatile uint16_t *)(uintptr_t)0xB8000)
#define VGA_COLS 80
#define VGA_ROWS 25

static uint8_t cur_row = 0;
static uint8_t cur_col = 0;
static uint8_t fg_color = 7;   /* light grey */
static uint8_t bg_color = 0;   /* black      */

static uint16_t make_cell(char c) {
    uint8_t attr = (uint8_t)((bg_color << 4) | (fg_color & 0x0F));
    return (uint16_t)(((uint16_t)attr << 8) | (uint8_t)c);
}

static void update_hw_cursor(void) {
    uint16_t pos = (uint16_t)(cur_row * VGA_COLS + cur_col);
    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));
    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}

static void scroll_up(void) {
    for (int i = 0; i < (VGA_ROWS - 1) * VGA_COLS; i++) {
        VGA_TEXT[i] = VGA_TEXT[i + VGA_COLS];
    }
    for (int i = (VGA_ROWS - 1) * VGA_COLS; i < VGA_ROWS * VGA_COLS; i++) {
        VGA_TEXT[i] = make_cell(' ');
    }
    cur_row = VGA_ROWS - 1;
}

static void new_line(void) {
    cur_col = 0;
    if (cur_row + 1 >= VGA_ROWS) {
        scroll_up();
    } else {
        cur_row++;
    }
}

static void put_cell(char c) {
    VGA_TEXT[cur_row * VGA_COLS + cur_col] = make_cell(c);
    if (++cur_col >= VGA_COLS) {
        new_line();
    }
}

void os_putc(char c) {
    switch (c) {
    case '\n':
        new_line();
        break;
    case '\r':
        cur_col = 0;
        break;
    case '\t': {
        int spaces = 8 - (cur_col % 8);
        for (int i = 0; i < spaces; i++) {
            put_cell(' ');
        }
        break;
    }
    case '\b':
        if (cur_col > 0) {
            cur_col--;
            VGA_TEXT[cur_row * VGA_COLS + cur_col] = make_cell(' ');
        }
        break;
    default:
        put_cell(c);
        break;
    }
    update_hw_cursor();
    serial_write_char(c);
}

void os_puts(const char *s) {
    while (*s) {
        os_putc(*s++);
    }
}

void os_clear(void) {
    for (int i = 0; i < VGA_ROWS * VGA_COLS; i++) {
        VGA_TEXT[i] = make_cell(' ');
    }
    cur_row = 0;
    cur_col = 0;
    update_hw_cursor();
}

void os_set_cursor(uint8_t row, uint8_t col) {
    if (row >= VGA_ROWS || col >= VGA_COLS) {
        return;
    }
    cur_row = row;
    cur_col = col;
    update_hw_cursor();
}

void os_set_color(uint8_t fg, uint8_t bg) {
    fg_color = fg & 0x0F;
    bg_color = bg & 0x0F;
}

uint8_t os_rows(void) {
    return VGA_ROWS;
}

uint8_t os_cols(void) {
    return VGA_COLS;
}

void os_get_cursor(uint8_t *row, uint8_t *col) {
    if (row) {
        *row = cur_row;
    }
    if (col) {
        *col = cur_col;
    }
}
