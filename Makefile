# AEGIS OS build. Kernel sources: kernel/. Upper layer sources: userspace/ (all .c files).
CC      := gcc
AS      := as
LD      := ld

ARCH_FLAGS := -m64 -mcmodel=small -mno-red-zone -mno-sse -mno-sse2 -mno-mmx -fno-pic -fno-pie
CFLAGS  := -std=c11 -ffreestanding -fno-builtin -fno-stack-protector -fno-common \
           -fno-tree-loop-distribute-patterns -fno-asynchronous-unwind-tables \
           -O2 -Wall -Wextra -Wno-unused-parameter -MMD -MP \
           -I include -I kernel/include -I userspace $(ARCH_FLAGS)
ASFLAGS := --64
LDFLAGS := -nostdlib -n -z max-page-size=4096 -T kernel/boot/linker.ld

BUILD    := build
DISK     := $(BUILD)/disk.img
KERNEL_C := $(shell find kernel -name '*.c')
KERNEL_S := $(shell find kernel -name '*.S')
USER_C   := $(shell find userspace -name '*.c' 2>/dev/null)
OBJS     := $(KERNEL_C:%.c=$(BUILD)/%.o) $(KERNEL_S:%.S=$(BUILD)/%.o) $(USER_C:%.c=$(BUILD)/%.o)
DEPS     := $(OBJS:.o=.d)

.PHONY: all iso run test clean

all: $(BUILD)/aegis.elf

-include $(DEPS)

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.S
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $< -o $@

$(BUILD)/aegis.elf: $(OBJS) kernel/boot/linker.ld
	$(LD) $(LDFLAGS) -o $@ $(OBJS)

iso: $(BUILD)/aegis.iso

$(BUILD)/aegis.iso: $(BUILD)/aegis.elf grub/grub.cfg
	rm -rf $(BUILD)/iso
	mkdir -p $(BUILD)/iso/boot/grub
	cp $(BUILD)/aegis.elf $(BUILD)/iso/boot/aegis.elf
	cp grub/grub.cfg $(BUILD)/iso/boot/grub/grub.cfg
	grub-mkrescue -o $@ $(BUILD)/iso

# 8 MiB blank disk, created once; delete it to start from an empty disk.
$(DISK):
	@mkdir -p $(BUILD)
	dd if=/dev/zero of=$@ bs=1M count=8 status=none

run: $(BUILD)/aegis.iso $(DISK)
	qemu-system-x86_64 -cdrom $(BUILD)/aegis.iso -hda $(DISK) -m 256 -no-reboot -serial stdio

test: $(BUILD)/aegis.iso $(DISK)
	timeout 10 qemu-system-x86_64 -cdrom $(BUILD)/aegis.iso -hda $(DISK) -m 256 -display none -no-reboot -serial file:$(BUILD)/serial.log ; true

clean:
	rm -rf $(BUILD)
