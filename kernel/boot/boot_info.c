#include "kernel.h"

struct mb2_tag {
    uint32_t type;
    uint32_t size;
};

static const uint8_t *g_info = 0;
static uint32_t g_info_size = 0;
static const char *g_loader_name = 0;
static const char *g_cmdline = 0;

void boot_info_init(uint64_t info_addr) {
    if (info_addr == 0 || info_addr > 0xFFFFFFFFu) {
        os_panic("invalid Multiboot2 info pointer");
    }

    const uint8_t *base = (const uint8_t *)(uintptr_t)info_addr;
    uint32_t total = *(const uint32_t *)base;
    if (total < 16) {
        os_panic("Multiboot2 info block is too small");
    }

    g_info = base;
    g_info_size = total;

    const uint8_t *p = base + 8;
    const uint8_t *end = base + total;
    while (p + sizeof(struct mb2_tag) <= end) {
        const struct mb2_tag *tag = (const struct mb2_tag *)p;
        if (tag->type == 0) {
            break;
        }
        if (tag->size < 8) {
            os_panic("corrupt Multiboot2 tag");
        }
        if (tag->type == 1) {
            g_cmdline = (const char *)(p + 8);
        } else if (tag->type == 2) {
            g_loader_name = (const char *)(p + 8);
        }
        p += (tag->size + 7u) & ~7u;
    }
}

/* Returns the tag header (type, size, payload...) for the first tag of the given type. */
const void *boot_find_tag(uint32_t type) {
    if (!g_info) {
        return 0;
    }
    const uint8_t *p = g_info + 8;
    const uint8_t *end = g_info + g_info_size;
    while (p + sizeof(struct mb2_tag) <= end) {
        const struct mb2_tag *tag = (const struct mb2_tag *)p;
        if (tag->type == 0) {
            break;
        }
        if (tag->type == type) {
            return p;
        }
        p += (tag->size + 7u) & ~7u;
    }
    return 0;
}

/* First address after the Multiboot2 information block. */
uint64_t boot_info_end(void) {
    return g_info ? (uint64_t)(uintptr_t)(g_info + g_info_size) : 0;
}

const char *boot_loader_name(void) {
    return g_loader_name;
}

const char *boot_cmdline(void) {
    return g_cmdline;
}
