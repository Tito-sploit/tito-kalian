#include "lib/string.h"

size_t u_strlen(const char *s)
{
    size_t n = 0;

    if (!s)
        return 0;

    while (s[n])
        n++;

    return n;
}

int u_strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }

    return (unsigned char)*a - (unsigned char)*b;
}

int u_strncmp(const char *a, const char *b, size_t n)
{
    while (n && *a && *a == *b) {
        a++;
        b++;
        n--;
    }

    if (!n)
        return 0;

    return (unsigned char)*a - (unsigned char)*b;
}

char *u_strncpy(char *dst, const char *src, size_t n)
{
    size_t i = 0;

    while (i < n && src[i]) {
        dst[i] = src[i];
        i++;
    }

    while (i < n) {
        dst[i++] = '\0';
    }

    return dst;
}

void *u_memcpy(void *dst, const void *src, size_t n)
{
    unsigned char *d = (unsigned char *)dst;
    const unsigned char *s = (const unsigned char *)src;

    for (size_t i = 0; i < n; i++)
        d[i] = s[i];

    return dst;
}

void *u_memset(void *dst, int value, size_t n)
{
    unsigned char *d = (unsigned char *)dst;

    for (size_t i = 0; i < n; i++)
        d[i] = (unsigned char)value;

    return dst;
}

int u_memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = (const unsigned char *)a;
    const unsigned char *y = (const unsigned char *)b;

    for (size_t i = 0; i < n; i++) {
        if (x[i] != y[i])
            return (int)x[i] - (int)y[i];
    }

    return 0;
}

size_t u_utoa(uint64_t value, char *buf)
{
    char tmp[21];
    size_t n = 0;

    do {
        tmp[n++] = (char)('0' + value % 10);
        value /= 10;
    } while (value);

    for (size_t i = 0; i < n; i++)
        buf[i] = tmp[n - 1 - i];

    buf[n] = '\0';

    return n;
}

size_t u_utox(uint64_t value, char *buf)
{
    static const char digits[] = "0123456789abcdef";

    char tmp[17];
    size_t n = 0;

    do {
        tmp[n++] = digits[value & 0xF];
        value >>= 4;
    } while (value);

    for (size_t i = 0; i < n; i++)
        buf[i] = tmp[n - 1 - i];

    buf[n] = '\0';

    return n;
}

int u_atoi(const char *s)
{
    int sign = 1;
    int result = 0;

    if (!s)
        return 0;

    while (*s == ' ' || *s == '\t')
        s++;

    if (*s == '-') {
        sign = -1;
        s++;
    } else if (*s == '+') {
        s++;
    }

    while (*s >= '0' && *s <= '9') {
        result = result * 10 + (*s - '0');
        s++;
    }

    return result * sign;
}
