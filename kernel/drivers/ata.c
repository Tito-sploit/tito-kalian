#include "kernel.h"

/* ATA PIO driver for the primary master drive (LBA28, polled). */

#define ATA_DATA       0x1F0
#define ATA_FEATURES   0x1F1
#define ATA_COUNT      0x1F2
#define ATA_LBA0       0x1F3
#define ATA_LBA1       0x1F4
#define ATA_LBA2       0x1F5
#define ATA_DRIVE      0x1F6
#define ATA_STATUS     0x1F7
#define ATA_COMMAND    0x1F7
#define ATA_ALTSTATUS  0x3F6

#define ATA_SR_ERR     0x01
#define ATA_SR_DRQ     0x08
#define ATA_SR_DF      0x20
#define ATA_SR_BSY     0x80

#define ATA_CMD_READ      0x20
#define ATA_CMD_WRITE     0x30
#define ATA_CMD_FLUSH     0xE7
#define ATA_CMD_IDENTIFY  0xEC

#define ATA_SECTOR      512u
#define ATA_CHUNK       255u          /* sectors per PIO command (count 0 would mean 256) */
#define ATA_MAX_LBA28   0x0FFFFFFFu
#define ATA_TIMEOUT     1000000u

static uint32_t ata_sector_total = 0;

static void ata_delay(void) {
    for (int i = 0; i < 4; i++) {
        (void)inb(ATA_ALTSTATUS);
    }
}

static int ata_wait_ready(void) {
    for (uint32_t i = 0; i < ATA_TIMEOUT; i++) {
        if (!(inb(ATA_STATUS) & ATA_SR_BSY)) {
            return 0;
        }
    }
    return -1;
}

static int ata_wait_data(void) {
    for (uint32_t i = 0; i < ATA_TIMEOUT; i++) {
        uint8_t status = inb(ATA_STATUS);
        if (status & (ATA_SR_ERR | ATA_SR_DF)) {
            return -1;
        }
        if (!(status & ATA_SR_BSY) && (status & ATA_SR_DRQ)) {
            return 0;
        }
    }
    return -1;
}

static int ata_check_errors(void) {
    uint8_t status = inb(ATA_STATUS);
    return (status & (ATA_SR_ERR | ATA_SR_DF)) ? -1 : 0;
}

static void ata_setup(uint32_t lba, uint8_t count, uint8_t command) {
    outb(ATA_DRIVE, (uint8_t)(0xE0 | ((lba >> 24) & 0x0F)));
    ata_delay();
    outb(ATA_FEATURES, 0);
    outb(ATA_COUNT, count);
    outb(ATA_LBA0, (uint8_t)lba);
    outb(ATA_LBA1, (uint8_t)(lba >> 8));
    outb(ATA_LBA2, (uint8_t)(lba >> 16));
    outb(ATA_COMMAND, command);
}

void ata_init(void) {
    outb(ATA_DRIVE, 0xA0);
    ata_delay();
    outb(ATA_COUNT, 0);
    outb(ATA_LBA0, 0);
    outb(ATA_LBA1, 0);
    outb(ATA_LBA2, 0);
    outb(ATA_COMMAND, ATA_CMD_IDENTIFY);

    uint8_t status = inb(ATA_STATUS);
    if (status == 0 || status == 0xFF) {
        os_log("[boot] no disk on primary master");
        return;
    }
    if (ata_wait_ready() != 0) {
        os_log("[boot] disk did not respond to IDENTIFY");
        return;
    }
    if (inb(ATA_LBA1) != 0 || inb(ATA_LBA2) != 0) {
        os_log("[boot] primary master is not an ATA disk");
        return;
    }
    if (ata_wait_data() != 0) {
        os_log("[boot] disk IDENTIFY failed");
        return;
    }

    uint16_t id[256];
    for (int i = 0; i < 256; i++) {
        id[i] = inw(ATA_DATA);
    }

    uint32_t sectors = (uint32_t)id[60] | ((uint32_t)id[61] << 16);
    if (sectors == 0) {
        os_log("[boot] disk reports zero sectors");
        return;
    }
    if (sectors > ATA_MAX_LBA28) {
        sectors = ATA_MAX_LBA28;
    }

    ata_sector_total = sectors;

    char line[96];
    size_t p = 0;
    p = k_append(line, p, sizeof line, "[boot] disk ready: ");
    p = k_append_dec(line, p, sizeof line, sectors);
    p = k_append(line, p, sizeof line, " sectors");
    os_log(line);
}

static int ata_read_chunk(uint32_t lba, uint32_t count, uint8_t *out) {
    if (ata_wait_ready() != 0) {
        return -1;
    }
    ata_setup(lba, (uint8_t)count, ATA_CMD_READ);

    for (uint32_t s = 0; s < count; s++) {
        if (ata_wait_data() != 0) {
            return -1;
        }
        uint8_t *dst = out + (size_t)s * ATA_SECTOR;
        for (uint32_t i = 0; i < ATA_SECTOR / 2; i++) {
            uint16_t word = inw(ATA_DATA);
            dst[2 * i] = (uint8_t)word;
            dst[2 * i + 1] = (uint8_t)(word >> 8);
        }
    }

    return ata_check_errors();
}

static int ata_write_chunk(uint32_t lba, uint32_t count, const uint8_t *in) {
    if (ata_wait_ready() != 0) {
        return -1;
    }
    ata_setup(lba, (uint8_t)count, ATA_CMD_WRITE);

    for (uint32_t s = 0; s < count; s++) {
        if (ata_wait_data() != 0) {
            return -1;
        }
        const uint8_t *src = in + (size_t)s * ATA_SECTOR;
        for (uint32_t i = 0; i < ATA_SECTOR / 2; i++) {
            uint16_t word = (uint16_t)(src[2 * i] | ((uint16_t)src[2 * i + 1] << 8));
            outw(ATA_DATA, word);
        }
    }

    outb(ATA_COMMAND, ATA_CMD_FLUSH);
    if (ata_wait_ready() != 0) {
        return -1;
    }
    return ata_check_errors();
}

uint32_t os_sector_count(void) {
    return ata_sector_total;
}

int os_sector_read(uint32_t lba, uint32_t count, void *buf) {
    if (count == 0) {
        return 0;
    }
    if (!buf || !ata_sector_total) {
        return -1;
    }
    if (lba >= ata_sector_total || count > ata_sector_total - lba) {
        return -1;
    }

    uint8_t *out = (uint8_t *)buf;
    while (count) {
        uint32_t n = count > ATA_CHUNK ? ATA_CHUNK : count;
        if (ata_read_chunk(lba, n, out) != 0) {
            return -1;
        }
        out += (size_t)n * ATA_SECTOR;
        lba += n;
        count -= n;
    }
    return 0;
}

int os_sector_write(uint32_t lba, uint32_t count, const void *buf) {
    if (count == 0) {
        return 0;
    }
    if (!buf || !ata_sector_total) {
        return -1;
    }
    if (lba >= ata_sector_total || count > ata_sector_total - lba) {
        return -1;
    }

    const uint8_t *in = (const uint8_t *)buf;
    while (count) {
        uint32_t n = count > ATA_CHUNK ? ATA_CHUNK : count;
        if (ata_write_chunk(lba, n, in) != 0) {
            return -1;
        }
        in += (size_t)n * ATA_SECTOR;
        lba += n;
        count -= n;
    }
    return 0;
}
