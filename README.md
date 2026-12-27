# AEGIS OS - Task 1: Boot and Console

Scope of this task (complete, not a draft):
- Multiboot2 entry through GRUB, 32-bit to 64-bit long-mode transition,
  identity-mapped page tables for the first 1 GiB, 64 KiB kernel stack.
- VGA text console: os_putc, os_puts, os_clear, os_set_cursor, os_set_color,
  os_rows, os_cols (hardware cursor, scrolling, tabs, backspace).
- COM1 serial output: os_log (also mirrors all console output).
- Multiboot2 information parsing (bootloader name, command line).
- os_panic, os_reboot (keyboard controller reset with triple-fault fallback),
  os_shutdown (ACPI power-off requests for QEMU and Bochs-compatible machines).
- Calls upper_main() from include/os_api.h; if the upper layer is not linked
  the kernel reports it and halts.

Not in this task (next tasks): keyboard, timer, memory allocator, disk driver.

## Build and run
    make           # build/aegis.elf
    make iso       # build/aegis.iso (bootable with GRUB)
    make run       # boot in QEMU with a window and serial on the terminal
    make test      # headless boot, serial log in build/serial.log

Requires: gcc, binutils, make, grub-pc-bin, grub-common, xorriso, mtools, qemu-system-x86.

## Layout
    include/os_api.h          shared contract (do not change without agreement)
    kernel/arch/boot.S        entry, long mode setup, Multiboot2 header
    kernel/boot/              linker script, kmain, Multiboot2 parser
    kernel/drivers/           VGA console, serial port
    kernel/system/            panic, reboot, shutdown
    kernel/lib/               freestanding string routines
    grub/grub.cfg             GRUB menu entry

## Task 2: Timer and keyboard (done)
- IDT with a stub for all 256 vectors (kernel/arch/isr.S, kernel/arch/idt.c).
- PIC remapped to vectors 32-47; only IRQ0 (timer) and IRQ1 (keyboard) unmasked.
- PIT at 100 Hz: os_ticks(), os_sleep_ms().
- PS/2 keyboard via the i8042 controller (scan code set 1):
  letters, digits, symbols, Shift, Caps Lock, Ctrl (Ctrl+A..Z = 1..26),
  Enter, Tab, Backspace, Esc, arrows, Delete, keypad with NumLock,
  right Ctrl, keypad Enter and '/', Pause key discarded cleanly.
  Key buffer of 256 entries; os_getc() blocks with hlt, os_key_ready() polls.
- Not yet: keyboard LEDs (Caps/Num lamps are not driven), Alt-combos.
- Exceptions currently print a panic with RIP and error code; full register
  dump and page-fault details come in Task 3.

Test (tests/task2): build the test upper layer, then run keys.py to inject
key presses into QEMU and compare the printed KEY codes with the expected values.

## Task 3 (part): exceptions
- Any CPU exception prints a register dump (RIP, RSP, RFLAGS, segments, all
  general registers; CR2 and a decoded cause for page faults) and halts.
- Still to do: separate stack for double faults (IST/TSS).

## Task 4 (part): memory
- Heap built from the Multiboot2 memory map: largest usable RAM range above the
  kernel and below 1 GiB (the identity-mapped region).
- os_alloc/os_free: first-fit with block headers, zeroed allocations, and
  coalescing of adjacent free blocks. os_mem_total/os_mem_free report it.
- Still to do: RAM above 1 GiB (needs wider page tables).

## Task 5: disk
- ATA PIO driver for the primary master, LBA28 (up to 128 GiB), polled.
- os_sector_count/os_sector_read/os_sector_write.

## Task 6: upper layer integrated
- userspace/: lib, ui, fs (flat filesystem: 4 KB blocks, 128 files, 64 KB max),
  shell (history, line editing, 16 commands), main.
- Shell commands: help, clear, echo, mem, uptime, ls, cat, write, touch, rm,
  hexdump, format (type format-confirm), df, calc, reboot, shutdown.
- os_api.h gained one function: os_get_cursor(row, col), used by the shell
  and the status bar.

## Running the full system
    make run     # creates build/disk.img (8 MiB, blank) on first run
Type `format`, then `format-confirm`, to create the filesystem.

## Tests
- tests/task2/upper_test.c + keys.py: timer and keyboard checks.
- tests/task2/shell_e2e.py: boots the full system and types commands through
  the QEMU monitor (format, write, cat, ls, calc, df, mem, hexdump, rm, shutdown)
  and checks the serial output. Run after `make iso`, with build/disk.img present.
