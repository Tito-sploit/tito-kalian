#ifndef U_STRING_H
#define U_STRING_H

#include <stdint.h>
#include <stddef.h>

size_t u_strlen(const char *s);
int u_strcmp(const char *a, const char *b);
int u_strncmp(const char *a, const char *b, size_t n);
char *u_strncpy(char *dst, const char *src, size_t n);

void *u_memcpy(void *dst, const void *src, size_t n);
void *u_memset(void *dst, int value, size_t n);
int u_memcmp(const void *a, const void *b, size_t n);

size_t u_utoa(uint64_t value, char *buf);
size_t u_utox(uint64_t value, char *buf);
int u_atoi(const char *s);

#endif
