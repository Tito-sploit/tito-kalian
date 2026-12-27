#include "ui/ui.h"
#include "lib/string.h"
#include "os_api.h"

typedef __builtin_va_list u_va_list;

static void ui_put_unsigned(uint64_t value, unsigned int base)
{
    char buffer[32];
    size_t n = 0;

    static const char digits[] = "0123456789abcdef";

    do {
        buffer[n++] = digits[value % base];
        value /= base;
    } while (value && n < sizeof(buffer));

    while (n)
        os_putc(buffer[--n]);
}

void u_printf(const char *format, ...)
{
    u_va_list args;

    __builtin_va_start(args, format);

    while (*format) {
        if (*format != '%') {
            os_putc(*format++);
            continue;
        }

        format++;

        if (*format == '%') {
            os_putc('%');
            format++;
            continue;
        }

        if (*format == 'l' && format[1] == 'u') {
            uint64_t value = __builtin_va_arg(args, unsigned long);
            ui_put_unsigned(value, 10);
            format += 2;
            continue;
        }

        switch (*format) {
        case 's': {
            const char *s = __builtin_va_arg(args, const char *);
            os_puts(s ? s : "(null)");
            break;
        }

        case 'c': {
            int c = __builtin_va_arg(args, int);
            os_putc((char)c);
            break;
        }

        case 'd': {
            int value = __builtin_va_arg(args, int);

            if (value < 0) {
                os_putc('-');
                ui_put_unsigned((uint64_t)(-(int64_t)value), 10);
            } else {
                ui_put_unsigned((uint64_t)value, 10);
            }
            break;
        }

        case 'u': {
            unsigned int value = __builtin_va_arg(args, unsigned int);
            ui_put_unsigned(value, 10);
            break;
        }

        case 'x': {
            unsigned int value = __builtin_va_arg(args, unsigned int);
            ui_put_unsigned(value, 16);
            break;
        }

        default:
            os_putc('%');
            if (*format)
                os_putc(*format);
            break;
        }

        if (*format)
            format++;
    }

    __builtin_va_end(args);
}

void ui_banner(void)
{
    os_set_color(11, 0);

    os_puts("\n");
    os_puts("   ___    _____ ____ ___ ____\n");
    os_puts("  / _ |  / ___// __// __// __/\n");
    os_puts(" / __ | / /__ / _/ / _/ / _/  \n");
    os_puts("/_/ |_| \\___//___//___//___/   \n");

    os_set_color(15, 0);

    os_puts("\n");
    os_puts("  AEGIS OPERATING SYSTEM\n");

    os_set_color(8, 0);
    os_puts("  x86_64 | Freestanding C11 | Kernel Interface\n");

    os_set_color(10, 0);
    os_puts("  SYSTEM INITIALIZED\n\n");

    os_set_color(15, 0);
}

static void ui_bar_puts(const char *s, size_t *used, uint8_t limit)
{
    while (*s && *used < limit) {
        os_putc(*s++);
        (*used)++;
    }
}

/*
 * Draws the status bar on the top row without moving the caller's cursor.
 * The last column is never written: writing it would wrap and scroll the screen.
 */
void ui_status_bar(void)
{
    uint8_t saved_row = 0;
    uint8_t saved_col = 0;
    uint8_t limit = (uint8_t)(os_cols() - 1);
    size_t used = 0;

    char memory[24];
    char uptime[24];

    os_get_cursor(&saved_row, &saved_col);

    u_utoa((uint64_t)os_mem_free() / 1024, memory);
    u_utoa(os_ticks() / 100, uptime);

    os_set_cursor(0, 0);
    os_set_color(0, 11);

    ui_bar_puts(" AEGIS | FREE RAM: ", &used, limit);
    ui_bar_puts(memory, &used, limit);
    ui_bar_puts(" KB | UPTIME: ", &used, limit);
    ui_bar_puts(uptime, &used, limit);
    ui_bar_puts(" SEC ", &used, limit);

    while (used < limit) {
        os_putc(' ');
        used++;
    }

    os_set_color(15, 0);
    os_set_cursor(saved_row, saved_col);
}

void ui_draw_box(
    uint8_t row,
    uint8_t col,
    uint8_t height,
    uint8_t width,
    const char *title
)
{
    if (height < 2 || width < 2)
        return;

    uint8_t rows = os_rows();
    uint8_t cols = os_cols();

    if (row >= rows || col >= cols)
        return;

    if (height > rows - row)
        height = rows - row;

    if (width > cols - col)
        width = cols - col;

    if (height < 2 || width < 2)
        return;

    os_set_color(11, 0);

    os_set_cursor(row, col);
    os_putc('+');

    for (uint8_t i = 0; i < width - 2; i++)
        os_putc('-');

    os_putc('+');

    for (uint8_t r = 1; r < height - 1; r++) {
        os_set_cursor(row + r, col);
        os_putc('|');

        for (uint8_t c = 0; c < width - 2; c++)
            os_putc(' ');

        os_putc('|');
    }

    os_set_cursor(row + height - 1, col);
    os_putc('+');

    for (uint8_t i = 0; i < width - 2; i++)
        os_putc('-');

    os_putc('+');

    if (title && width > 4) {
        os_set_cursor(row, col + 2);
        os_puts(title);
    }

    os_set_color(15, 0);
}
