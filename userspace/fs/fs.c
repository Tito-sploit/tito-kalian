#include "fs/fs.h"
#include "lib/string.h"
#include "os_api.h"

#define FS_MAGIC        0x41454753U
#define FS_VERSION      1U

#define FS_BLOCK_SIZE   4096U
#define FS_SECTORS      8U

#define FS_INODES       128U
#define FS_INODE_SIZE   128U
#define FS_INODE_BLOCKS 4U

#define FS_MAX_FILE     65536U
#define FS_MAX_BLOCKS   16U
#define FS_NAME_LEN     32U

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t total_blocks;
    uint32_t inode_count;
} fs_superblock_t;

typedef struct {
    uint32_t used;
    uint32_t size;
    uint32_t blocks[FS_MAX_BLOCKS];
    char name[FS_NAME_LEN];
    uint8_t reserved[24];
} fs_inode_t;

static uint32_t fs_total_blocks;
static uint32_t fs_bitmap_blocks;
static uint32_t fs_inode_start;
static uint32_t fs_data_start;

static uint8_t *fs_bitmap;
static fs_inode_t *fs_inodes;
static uint8_t *fs_buffer;

static int fs_ready;

static int fs_block_read(uint32_t block, void *buffer)
{
    if (block >= fs_total_blocks)
        return -1;

    return os_sector_read(
        block * FS_SECTORS,
        FS_SECTORS,
        buffer
    );
}

static int fs_block_write(uint32_t block, const void *buffer)
{
    if (block >= fs_total_blocks)
        return -1;

    return os_sector_write(
        block * FS_SECTORS,
        FS_SECTORS,
        buffer
    );
}

static int fs_bit_get(uint32_t block)
{
    return (fs_bitmap[block / 8] >> (block % 8)) & 1;
}

static void fs_bit_set(uint32_t block)
{
    fs_bitmap[block / 8] |= (uint8_t)(1U << (block % 8));
}

static void fs_bit_clear(uint32_t block)
{
    fs_bitmap[block / 8] &=
        (uint8_t)~(1U << (block % 8));
}

static int fs_save_bitmap(void)
{
    for (uint32_t i = 0; i < fs_bitmap_blocks; i++) {
        if (fs_block_write(
                1 + i,
                fs_bitmap + (size_t)i * FS_BLOCK_SIZE
            ) != 0)
            return -1;
    }

    return 0;
}

static int fs_save_inodes(void)
{
    uint8_t *data = (uint8_t *)fs_inodes;

    for (uint32_t i = 0; i < FS_INODE_BLOCKS; i++) {
        if (fs_block_write(
                fs_inode_start + i,
                data + (size_t)i * FS_BLOCK_SIZE
            ) != 0)
            return -1;
    }

    return 0;
}

static int fs_find(const char *name)
{
    if (!name)
        return -1;

    for (uint32_t i = 0; i < FS_INODES; i++) {
        if (fs_inodes[i].used &&
            u_strcmp(fs_inodes[i].name, name) == 0)
            return (int)i;
    }

    return -1;
}

static int fs_find_free_inode(void)
{
    for (uint32_t i = 0; i < FS_INODES; i++) {
        if (!fs_inodes[i].used)
            return (int)i;
    }

    return -1;
}

static int fs_alloc_block(void)
{
    for (uint32_t i = fs_data_start; i < fs_total_blocks; i++) {
        if (!fs_bit_get(i)) {
            fs_bit_set(i);
            return (int)i;
        }
    }

    return -1;
}

static void fs_release_blocks(fs_inode_t *inode)
{
    for (uint32_t i = 0; i < FS_MAX_BLOCKS; i++) {
        if (inode->blocks[i]) {
            fs_bit_clear(inode->blocks[i]);
            inode->blocks[i] = 0;
        }
    }
}

static void fs_release_memory(void)
{
    if (fs_bitmap)
        os_free(fs_bitmap);

    if (fs_inodes)
        os_free(fs_inodes);

    if (fs_buffer)
        os_free(fs_buffer);

    fs_bitmap = NULL;
    fs_inodes = NULL;
    fs_buffer = NULL;

    fs_ready = 0;
}

static int fs_allocate_memory(void)
{
    fs_bitmap = (uint8_t *)os_alloc(
        (size_t)fs_bitmap_blocks * FS_BLOCK_SIZE
    );

    fs_inodes = (fs_inode_t *)os_alloc(
        FS_INODES * sizeof(fs_inode_t)
    );

    fs_buffer = (uint8_t *)os_alloc(FS_BLOCK_SIZE);

    if (!fs_bitmap || !fs_inodes || !fs_buffer) {
        fs_release_memory();
        return -1;
    }

    return 0;
}

int fs_format(void)
{
    uint32_t sectors = os_sector_count();

    if (!sectors)
        return -1;

    uint32_t total = sectors / FS_SECTORS;

    if (total < 16)
        return -1;

    uint32_t bitmap_blocks = (total + 32767U) / 32768U;

    uint32_t inode_start = 1 + bitmap_blocks;
    uint32_t data_start = inode_start + FS_INODE_BLOCKS;

    if (data_start >= total)
        return -1;

    fs_release_memory();

    fs_total_blocks = total;
    fs_bitmap_blocks = bitmap_blocks;
    fs_inode_start = inode_start;
    fs_data_start = data_start;

    if (fs_allocate_memory() != 0)
        return -1;

    fs_superblock_t *super =
        (fs_superblock_t *)fs_buffer;

    u_memset(fs_buffer, 0, FS_BLOCK_SIZE);

    super->magic = FS_MAGIC;
    super->version = FS_VERSION;
    super->total_blocks = total;
    super->inode_count = FS_INODES;

    if (fs_block_write(0, fs_buffer) != 0) {
        fs_release_memory();
        return -1;
    }

    /*
     * Reserve superblock, bitmap, and inode table.
     */
    for (uint32_t i = 0; i < data_start; i++)
        fs_bit_set(i);

    /*
     * Mark unused bits beyond the physical disk.
     */
    for (uint32_t i = total; i < bitmap_blocks * 32768U; i++)
        fs_bit_set(i);

    if (fs_save_bitmap() != 0 ||
        fs_save_inodes() != 0) {
        fs_release_memory();
        return -1;
    }

    fs_ready = 1;

    return 0;
}

int fs_mount(void)
{
    uint32_t sectors = os_sector_count();

    if (!sectors)
        return -1;

    uint32_t disk_blocks = sectors / FS_SECTORS;

    if (disk_blocks < 16)
        return -1;

    uint8_t *temporary =
        (uint8_t *)os_alloc(FS_BLOCK_SIZE);

    if (!temporary)
        return -1;

    if (os_sector_read(0, FS_SECTORS, temporary) != 0) {
        os_free(temporary);
        return -1;
    }

    fs_superblock_t *super =
        (fs_superblock_t *)temporary;

    if (super->magic != FS_MAGIC ||
        super->version != FS_VERSION ||
        super->inode_count != FS_INODES ||
        super->total_blocks > disk_blocks ||
        super->total_blocks < 16) {
        os_free(temporary);
        return -1;
    }

    uint32_t total = super->total_blocks;

    os_free(temporary);

    uint32_t bitmap_blocks = (total + 32767U) / 32768U;
    uint32_t inode_start = 1 + bitmap_blocks;
    uint32_t data_start = inode_start + FS_INODE_BLOCKS;

    if (data_start >= total)
        return -1;

    fs_release_memory();

    fs_total_blocks = total;
    fs_bitmap_blocks = bitmap_blocks;
    fs_inode_start = inode_start;
    fs_data_start = data_start;

    if (fs_allocate_memory() != 0)
        return -1;

    for (uint32_t i = 0; i < bitmap_blocks; i++) {
        if (fs_block_read(
                1 + i,
                fs_bitmap + (size_t)i * FS_BLOCK_SIZE
            ) != 0) {
            fs_release_memory();
            return -1;
        }
    }

    uint8_t *inode_data = (uint8_t *)fs_inodes;

    for (uint32_t i = 0; i < FS_INODE_BLOCKS; i++) {
        if (fs_block_read(
                inode_start + i,
                inode_data + (size_t)i * FS_BLOCK_SIZE
            ) != 0) {
            fs_release_memory();
            return -1;
        }
    }

    /*
     * Validate inode entries before using them.
     */
    for (uint32_t i = 0; i < FS_INODES; i++) {
        fs_inode_t *inode = &fs_inodes[i];

        if (!inode->used)
            continue;

        if (inode->used != 1 ||
            inode->size > FS_MAX_FILE ||
            inode->name[FS_NAME_LEN - 1] != '\0') {
            fs_release_memory();
            return -1;
        }

        uint32_t needed =
            (inode->size + FS_BLOCK_SIZE - 1) / FS_BLOCK_SIZE;

        for (uint32_t j = 0; j < FS_MAX_BLOCKS; j++) {
            uint32_t block = inode->blocks[j];

            if (j < needed) {
                if (block < data_start ||
                    block >= total ||
                    !fs_bit_get(block)) {
                    fs_release_memory();
                    return -1;
                }
            } else if (block != 0) {
                fs_release_memory();
                return -1;
            }
        }
    }

    fs_ready = 1;

    return 0;
}

int fs_create(const char *name)
{
    if (!fs_ready || !name)
        return -1;

    size_t len = u_strlen(name);

    if (!len || len >= FS_NAME_LEN)
        return -1;

    if (fs_find(name) >= 0)
        return -1;

    int index = fs_find_free_inode();

    if (index < 0)
        return -1;

    fs_inode_t *inode = &fs_inodes[index];

    u_memset(inode, 0, sizeof(*inode));

    inode->used = 1;
    u_strncpy(inode->name, name, FS_NAME_LEN - 1);

    if (fs_save_inodes() != 0) {
        u_memset(inode, 0, sizeof(*inode));
        return -1;
    }

    return 0;
}

int fs_write(const char *name, const void *buf, size_t len)
{
    if (!fs_ready || !name || (!buf && len))
        return -1;

    if (len > FS_MAX_FILE)
        return -1;

    int index = fs_find(name);

    if (index < 0)
        return -1;

    fs_inode_t *inode = &fs_inodes[index];

    uint32_t needed =
        (uint32_t)((len + FS_BLOCK_SIZE - 1) / FS_BLOCK_SIZE);

    uint32_t allocated[FS_MAX_BLOCKS];

    for (uint32_t i = 0; i < FS_MAX_BLOCKS; i++)
        allocated[i] = 0;

    /*
     * Allocate new blocks before releasing the old ones.
     * This prevents losing the old file if allocation fails.
     */
    for (uint32_t i = 0; i < needed; i++) {
        int block = fs_alloc_block();

        if (block < 0) {
            for (uint32_t j = 0; j < i; j++)
                fs_bit_clear(allocated[j]);

            return -1;
        }

        allocated[i] = (uint32_t)block;
    }

    const uint8_t *source = (const uint8_t *)buf;
    size_t offset = 0;

    for (uint32_t i = 0; i < needed; i++) {
        u_memset(fs_buffer, 0, FS_BLOCK_SIZE);

        size_t amount = len - offset;

        if (amount > FS_BLOCK_SIZE)
            amount = FS_BLOCK_SIZE;

        u_memcpy(fs_buffer, source + offset, amount);

        if (fs_block_write(allocated[i], fs_buffer) != 0) {
            for (uint32_t j = 0; j < needed; j++)
                fs_bit_clear(allocated[j]);

            return -1;
        }

        offset += amount;
    }

    uint32_t old_blocks[FS_MAX_BLOCKS];

    for (uint32_t i = 0; i < FS_MAX_BLOCKS; i++) {
        old_blocks[i] = inode->blocks[i];
        inode->blocks[i] = allocated[i];
    }

    uint32_t old_size = inode->size;

    inode->size = (uint32_t)len;

    /*
     * Persist allocation before committing inode changes.
     */
    if (fs_save_bitmap() != 0 ||
        fs_save_inodes() != 0) {

        inode->size = old_size;

        for (uint32_t i = 0; i < FS_MAX_BLOCKS; i++)
            inode->blocks[i] = old_blocks[i];

        for (uint32_t i = 0; i < needed; i++)
            fs_bit_clear(allocated[i]);

        fs_save_bitmap();
        fs_save_inodes();

        return -1;
    }

    /*
     * Old blocks are no longer referenced.
     */
    for (uint32_t i = 0; i < FS_MAX_BLOCKS; i++) {
        if (old_blocks[i])
            fs_bit_clear(old_blocks[i]);
    }

    if (fs_save_bitmap() != 0)
        return -1;

    return 0;
}

long fs_read(const char *name, void *buf, size_t max)
{
    if (!fs_ready || !name || (!buf && max))
        return -1;

    int index = fs_find(name);

    if (index < 0)
        return -1;

    fs_inode_t *inode = &fs_inodes[index];

    size_t amount = inode->size;

    if (amount > max)
        amount = max;

    uint8_t *destination = (uint8_t *)buf;
    size_t offset = 0;

    while (offset < amount) {
        uint32_t block_index =
            (uint32_t)(offset / FS_BLOCK_SIZE);

        size_t block_offset = offset % FS_BLOCK_SIZE;

        if (fs_block_read(
                inode->blocks[block_index],
                fs_buffer
            ) != 0)
            return -1;

        size_t count = FS_BLOCK_SIZE - block_offset;

        if (count > amount - offset)
            count = amount - offset;

        u_memcpy(
            destination + offset,
            fs_buffer + block_offset,
            count
        );

        offset += count;
    }

    return (long)amount;
}

int fs_delete(const char *name)
{
    if (!fs_ready || !name)
        return -1;

    int index = fs_find(name);

    if (index < 0)
        return -1;

    fs_inode_t *inode = &fs_inodes[index];

    fs_inode_t old = *inode;

    fs_release_blocks(inode);
    u_memset(inode, 0, sizeof(*inode));

    if (fs_save_bitmap() != 0 ||
        fs_save_inodes() != 0) {

        *inode = old;

        for (uint32_t i = 0; i < FS_MAX_BLOCKS; i++) {
            if (inode->blocks[i])
                fs_bit_set(inode->blocks[i]);
        }

        fs_save_bitmap();
        fs_save_inodes();

        return -1;
    }

    return 0;
}

long fs_size(const char *name)
{
    if (!fs_ready || !name)
        return -1;

    int index = fs_find(name);

    if (index < 0)
        return -1;

    return (long)fs_inodes[index].size;
}

size_t fs_free_space(void)
{
    if (!fs_ready)
        return 0;

    size_t free_blocks = 0;

    for (uint32_t i = fs_data_start; i < fs_total_blocks; i++) {
        if (!fs_bit_get(i))
            free_blocks++;
    }

    return free_blocks * FS_BLOCK_SIZE;
}

int fs_list(void (*cb)(const char *name, size_t size))
{
    if (!fs_ready || !cb)
        return -1;

    int count = 0;

    for (uint32_t i = 0; i < FS_INODES; i++) {
        if (fs_inodes[i].used) {
            cb(
                fs_inodes[i].name,
                fs_inodes[i].size
            );

            count++;
        }
    }

    return count;
}
