#ifndef U_UI_H
#define U_UI_H

#include <stdint.h>
#include <stddef.h>

void u_printf(const char *format, ...);

void ui_banner(void);
void ui_status_bar(void);

void ui_draw_box(
    uint8_t row,
    uint8_t col,
    uint8_t height,
    uint8_t width,
    const char *title
);

#endif
