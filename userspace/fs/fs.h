#ifndef U_FS_H
#define U_FS_H

#include <stdint.h>
#include <stddef.h>

int fs_format(void);
int fs_mount(void);

int fs_create(const char *name);
int fs_write(const char *name, const void *buf, size_t len);

long fs_read(const char *name, void *buf, size_t max);

int fs_delete(const char *name);
long fs_size(const char *name);

size_t fs_free_space(void);

int fs_list(void (*cb)(const char *name, size_t size));

#endif
