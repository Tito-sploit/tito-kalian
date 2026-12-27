#include "kernel.h"

void *memset(void *dst, int value, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    while (n--) {
        *d++ = (uint8_t)value;
    }
    return dst;
}

void *memcpy(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    while (n--) {
        *d++ = *s++;
    }
    return dst;
}

void *memmove(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    if (d == s || n == 0) {
        return dst;
    }
    if (d < s) {
        while (n--) {
            *d++ = *s++;
        }
    } else {
        d += n;
        s += n;
        while (n--) {
            *--d = *--s;
        }
    }
    return dst;
}

int memcmp(const void *a, const void *b, size_t n) {
    const uint8_t *x = (const uint8_t *)a;
    const uint8_t *y = (const uint8_t *)b;
    for (size_t i = 0; i < n; i++) {
        if (x[i] != y[i]) {
            return (int)x[i] - (int)y[i];
        }
    }
    return 0;
}

size_t k_strlen(const char *s) {
    size_t n = 0;
    while (s[n]) {
        n++;
    }
    return n;
}

/* Append a string to dst[0..cap) starting at pos; always NUL-terminates. */
size_t k_append(char *dst, size_t pos, size_t cap, const char *src) {
    while (*src != '\0' && pos + 1 < cap) {
        dst[pos++] = *src++;
    }
    if (pos < cap) {
        dst[pos] = '\0';
    }
    return pos;
}

size_t k_append_dec(char *dst, size_t pos, size_t cap, uint64_t value) {
    char tmp[21];
    char out[21];
    size_t n = 0;
    do {
        tmp[n++] = (char)('0' + (value % 10));
        value /= 10;
    } while (value != 0);
    for (size_t i = 0; i < n; i++) {
        out[i] = tmp[n - 1 - i];
    }
    out[n] = '\0';
    return k_append(dst, pos, cap, out);
}

size_t k_append_hex64(char *dst, size_t pos, size_t cap, uint64_t value) {
    static const char digits[] = "0123456789ABCDEF";
    char tmp[19];
    tmp[0] = '0';
    tmp[1] = 'x';
    for (int i = 0; i < 16; i++) {
        tmp[2 + i] = digits[(value >> (60 - 4 * i)) & 0xF];
    }
    tmp[18] = '\0';
    return k_append(dst, pos, cap, tmp);
}
