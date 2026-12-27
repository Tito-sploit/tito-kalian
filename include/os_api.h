#ifndef OS_API_H
#define OS_API_H

#include <stdint.h>
#include <stddef.h>

/* ===== Console (kernel) ===== */
void     os_putc(char c);
void     os_puts(const char *s);
void     os_clear(void);
void     os_set_cursor(uint8_t row, uint8_t col);
void     os_get_cursor(uint8_t *row, uint8_t *col);   /* added: needed by the shell */
void     os_set_color(uint8_t fg, uint8_t bg);        /* VGA colors 0-15 */
uint8_t  os_rows(void);                                /* 25 */
uint8_t  os_cols(void);                                /* 80 */

/* ===== Keyboard (kernel) ===== */
#define KEY_BACKSPACE 0x08
#define KEY_TAB       0x09
#define KEY_ENTER     0x0A
#define KEY_ESC       0x1B
#define KEY_DELETE    0x7F
#define KEY_UP        0x101
#define KEY_DOWN      0x102
#define KEY_LEFT      0x103
#define KEY_RIGHT     0x104

int      os_getc(void);            /* blocks until a key; returns ASCII or KEY_* */
int      os_key_ready(void);       /* 1 if a key is waiting, else 0 */

/* ===== Time (kernel) ===== */
uint64_t os_ticks(void);           /* PIT ticks since boot, 100 per second */
void     os_sleep_ms(uint32_t ms);

/* ===== Memory (kernel) ===== */
void    *os_alloc(size_t size);    /* zeroed; NULL on failure */
void     os_free(void *ptr);
size_t   os_mem_total(void);       /* bytes */
size_t   os_mem_free(void);

/* ===== Block storage (kernel) ===== */
#define OS_SECTOR_SIZE 512
uint32_t os_sector_count(void);    /* 0 if no disk */
int      os_sector_read(uint32_t lba, uint32_t count, void *buf);   /* 0 ok, -1 error */
int      os_sector_write(uint32_t lba, uint32_t count, const void *buf);

/* ===== System (kernel) ===== */
void     os_reboot(void);
void     os_shutdown(void);
void     os_panic(const char *msg); /* prints and halts */
void     os_log(const char *msg);   /* debug output to serial */

/* ===== Upper layer (YOUR code, entry point) ===== */
void     upper_main(void);          /* called by kernel; never returns */

#endif
