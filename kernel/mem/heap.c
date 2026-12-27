#include "kernel.h"

#define HEAP_ALIGN      16u
#define HEAP_HDR        ((size_t)sizeof(struct heap_block))
#define HEAP_MIN_BLOCK  16u
#define HEAP_MAGIC      0xA11C0DEDu
#define HEAP_LIMIT      0x40000000ull     /* identity-mapped region: first 1 GiB */
#define MB2_TAG_MMAP    6u                /* Multiboot2 memory map tag           */
#define MMAP_AVAILABLE  1u

extern char kernel_end[];

struct heap_block {
    uint64_t size;      /* payload bytes that follow this header */
    uint32_t free;
    uint32_t magic;
};

static uint8_t *heap_base = 0;
static uint8_t *heap_limit = 0;
static int heap_ready = 0;

static uint64_t align_up(uint64_t value, uint64_t align) {
    return (value + align - 1) & ~(align - 1);
}

static uint64_t read_u64(const uint8_t *p) {
    uint64_t v;
    memcpy(&v, p, sizeof v);
    return v;
}

static uint32_t read_u32(const uint8_t *p) {
    uint32_t v;
    memcpy(&v, p, sizeof v);
    return v;
}

/*
 * Chooses the largest usable RAM range that lies above the kernel image and
 * the Multiboot2 information block, and below the identity-mapped limit.
 */
void mem_init(void) {
    uint64_t low = (uint64_t)(uintptr_t)kernel_end;
    uint64_t info_end = boot_info_end();
    if (info_end > low) {
        low = info_end;
    }
    low = align_up(low, 4096);

    const uint8_t *tag = (const uint8_t *)boot_find_tag(MB2_TAG_MMAP);
    if (!tag) {
        os_panic("Multiboot2 memory map is missing");
    }

    uint32_t tag_size = read_u32(tag + 4);
    uint32_t entry_size = read_u32(tag + 8);
    if (tag_size < 16 || entry_size < 24) {
        os_panic("Multiboot2 memory map is malformed");
    }

    uint64_t best_lo = 0;
    uint64_t best_hi = 0;

    for (const uint8_t *e = tag + 16; e + entry_size <= tag + tag_size; e += entry_size) {
        uint64_t base = read_u64(e);
        uint64_t length = read_u64(e + 8);
        uint32_t type = read_u32(e + 16);

        if (type != MMAP_AVAILABLE) {
            continue;
        }

        uint64_t start = base > low ? base : low;
        start = align_up(start, HEAP_ALIGN);

        uint64_t end = base + length;
        if (end > HEAP_LIMIT) {
            end = HEAP_LIMIT;
        }
        end &= ~(uint64_t)(HEAP_ALIGN - 1);

        if (end <= start) {
            continue;
        }
        if (end - start > best_hi - best_lo) {
            best_lo = start;
            best_hi = end;
        }
    }

    if (best_hi - best_lo < 256u * 1024u) {
        os_panic("not enough usable RAM below 1 GiB for the heap");
    }

    heap_base = (uint8_t *)(uintptr_t)best_lo;
    heap_limit = (uint8_t *)(uintptr_t)best_hi;

    struct heap_block *first = (struct heap_block *)heap_base;
    first->size = (uint64_t)(heap_limit - heap_base) - HEAP_HDR;
    first->free = 1;
    first->magic = HEAP_MAGIC;

    heap_ready = 1;
}

/* Merges every run of adjacent free blocks into one block. */
static void heap_coalesce(void) {
    uint8_t *p = heap_base;

    while (p < heap_limit) {
        struct heap_block *cur = (struct heap_block *)p;
        if (cur->magic != HEAP_MAGIC) {
            os_panic("heap corrupted");
        }

        uint8_t *next = p + HEAP_HDR + cur->size;

        if (cur->free && next < heap_limit) {
            struct heap_block *nb = (struct heap_block *)next;
            if (nb->magic != HEAP_MAGIC) {
                os_panic("heap corrupted");
            }
            if (nb->free) {
                cur->size += HEAP_HDR + nb->size;
                continue;
            }
        }
        p = next;
    }
}

void *os_alloc(size_t size) {
    if (!heap_ready || size == 0 || size > HEAP_LIMIT) {
        return 0;
    }

    uint64_t need = align_up(size, HEAP_ALIGN);
    uint8_t *p = heap_base;

    while (p < heap_limit) {
        struct heap_block *b = (struct heap_block *)p;
        if (b->magic != HEAP_MAGIC) {
            os_panic("heap corrupted");
        }

        if (b->free && b->size >= need) {
            if (b->size - need >= HEAP_HDR + HEAP_MIN_BLOCK) {
                struct heap_block *rest = (struct heap_block *)(p + HEAP_HDR + need);
                rest->size = b->size - need - HEAP_HDR;
                rest->free = 1;
                rest->magic = HEAP_MAGIC;
                b->size = need;
            }
            b->free = 0;

            uint8_t *payload = p + HEAP_HDR;
            memset(payload, 0, (size_t)b->size);
            return payload;
        }

        p += HEAP_HDR + b->size;
    }

    return 0;
}

void os_free(void *ptr) {
    if (!ptr || !heap_ready) {
        return;
    }

    uint8_t *payload = (uint8_t *)ptr;
    if (payload < heap_base + HEAP_HDR || payload >= heap_limit) {
        os_panic("free() of a pointer outside the heap");
    }

    struct heap_block *b = (struct heap_block *)(payload - HEAP_HDR);
    if (b->magic != HEAP_MAGIC || b->free) {
        os_panic("free() of an invalid or already freed block");
    }

    b->free = 1;
    heap_coalesce();
}

size_t os_mem_total(void) {
    return heap_ready ? (size_t)(heap_limit - heap_base) : 0;
}

size_t os_mem_free(void) {
    if (!heap_ready) {
        return 0;
    }

    size_t free_bytes = 0;
    uint8_t *p = heap_base;

    while (p < heap_limit) {
        struct heap_block *b = (struct heap_block *)p;
        if (b->magic != HEAP_MAGIC) {
            os_panic("heap corrupted");
        }
        if (b->free) {
            free_bytes += (size_t)b->size;
        }
        p += HEAP_HDR + b->size;
    }

    return free_bytes;
}
