/*
 * AEGIS kernel entry point.
 *
 * GRUB enters _start through the Multiboot2 protocol in 32-bit protected
 * mode with paging disabled. This code:
 *   1. verifies the Multiboot2 magic and CPU long-mode support,
 *   2. builds identity-mapped page tables for the first 1 GiB (2 MiB pages),
 *   3. enables PAE, sets EFER.LME, enables paging (long mode active),
 *   4. loads a 64-bit GDT and far-jumps into 64-bit code,
 *   5. calls kmain(multiboot2_info_address) on a 64 KiB kernel stack.
 */

    .set MB2_HEADER_MAGIC, 0xE85250D6
    .set MB2_ARCH_I386,    0
    .set MB2_BOOT_MAGIC,   0x36D76289
    .set PTE_PRESENT_RW,   0x3
    .set PDE_HUGE_RW,      0x83

/* ---------- Multiboot2 header ---------- */
    .section .multiboot2, "a"
    .align 8
mb2_header_start:
    .long MB2_HEADER_MAGIC
    .long MB2_ARCH_I386
    .long mb2_header_end - mb2_header_start
    .long -(MB2_HEADER_MAGIC + MB2_ARCH_I386 + (mb2_header_end - mb2_header_start))
    .word 0
    .word 0
    .long 8
mb2_header_end:

/* ---------- Uninitialised data ---------- */
    .section .bss
    .align 4096
pml4_table:     .skip 4096
pdpt_table:     .skip 4096
pd_table:       .skip 4096

    .align 16
stack_bottom:   .skip 65536
stack_top:

    .align 4
mb2_info_ptr:   .skip 4

/* ---------- 64-bit GDT ---------- */
    .section .rodata
    .align 8
gdt64:
    .quad 0x0000000000000000            /* 0x00: null               */
    .quad 0x00AF9A000000FFFF            /* 0x08: 64-bit code, DPL 0 */
    .quad 0x00AF92000000FFFF            /* 0x10: data, DPL 0        */
gdt64_end:

gdt64_ptr:
    .word gdt64_end - gdt64 - 1
    .long gdt64

/* ---------- Code ---------- */
    .section .text
    .code32
    .global _start
_start:
    cli
    movl %ebx, mb2_info_ptr             /* save Multiboot2 info pointer */

    cmpl $MB2_BOOT_MAGIC, %eax
    jne .Lerr_multiboot

    /* CPUID: extended leaf 0x80000001, EDX bit 29 = long mode */
    movl $0x80000000, %eax
    cpuid
    cmpl $0x80000001, %eax
    jb .Lerr_long_mode
    movl $0x80000001, %eax
    cpuid
    testl $(1 << 29), %edx
    jz .Lerr_long_mode

    /* PML4[0] -> PDPT */
    movl $pml4_table, %edi
    movl $pdpt_table, %eax
    orl  $PTE_PRESENT_RW, %eax
    movl %eax, 0(%edi)
    movl $0, 4(%edi)

    /* PDPT[0] -> PD */
    movl $pdpt_table, %edi
    movl $pd_table, %eax
    orl  $PTE_PRESENT_RW, %eax
    movl %eax, 0(%edi)
    movl $0, 4(%edi)

    /* PD[0..511] -> 2 MiB pages covering the first 1 GiB */
    movl $pd_table, %edi
    xorl %ecx, %ecx
.Lfill_pd:
    movl %ecx, %eax
    shll $21, %eax
    orl  $PDE_HUGE_RW, %eax
    movl %eax, (%edi,%ecx,8)
    movl $0, 4(%edi,%ecx,8)
    incl %ecx
    cmpl $512, %ecx
    jne .Lfill_pd

    /* CR3 = PML4 */
    movl $pml4_table, %eax
    movl %eax, %cr3

    /* CR4.PAE = 1 */
    movl %cr4, %eax
    orl  $(1 << 5), %eax
    movl %eax, %cr4

    /* IA32_EFER.LME = 1 */
    movl $0xC0000080, %ecx
    rdmsr
    orl  $(1 << 8), %eax
    wrmsr

    /* CR0.PG = 1, CR0.PE = 1 */
    movl %cr0, %eax
    orl  $0x80000001, %eax
    movl %eax, %cr0

    /* Load 64-bit GDT and far-jump into 64-bit code segment */
    movl $gdt64_ptr, %eax
    lgdt (%eax)
    ljmp $0x08, $long_mode_entry

.Lerr_multiboot:
    movw $0x4F4D, %ax                   /* 'M' : not loaded by Multiboot2 */
    jmp .Lerr_show
.Lerr_long_mode:
    movw $0x4F4C, %ax                   /* 'L' : CPU has no long mode     */
.Lerr_show:
    movl $0xB8000, %edi
    movw %ax, (%edi)
.Lerr_halt:
    hlt
    jmp .Lerr_halt

    .code64
long_mode_entry:
    movw $0x10, %ax
    movw %ax, %ds
    movw %ax, %es
    movw %ax, %ss
    xorw %ax, %ax
    movw %ax, %fs
    movw %ax, %gs

    movq $stack_top, %rsp
    movl mb2_info_ptr(%rip), %edi       /* first argument: info pointer */
    call kmain

.Lhang:
    cli
    hlt
    jmp .Lhang

    .section .note.GNU-stack, "", @progbits
