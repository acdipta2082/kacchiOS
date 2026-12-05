/* boot.S - Multiboot header and kernel entry point
 *
 * GRUB or QEMU (-kernel) finds the Multiboot header, loads the kernel in
 * 32-bit protected mode and jumps to "start".
 */
.section .multiboot
.align 4
.long 0x1BADB002                    /* Multiboot magic number */
.long 0x00000000                    /* Flags: no extra information requested */
.long -(0x1BADB002 + 0x00000000)   /* Checksum: magic + flags + checksum = 0 */

.section .bss
.align 16
stack_bottom:
    .skip 16384                     /* 16 KB stack for the kernel and the shell */
stack_top:

.section .text
.global start
.extern kmain

start:
    cli                             /* No interrupts until the IDT is set up */
    mov $stack_top, %esp            /* The stack grows down from stack_top */

    /* Zero the .bss section so C globals start at 0 */
    mov $__bss_start, %edi
    mov $__bss_end, %ecx
    sub %edi, %ecx
    xor %al, %al
    rep stosb

    call kmain                      /* Enter the C kernel; it should never return */

.halt:
    cli
    hlt
    jmp .halt
