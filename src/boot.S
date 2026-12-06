/* boot.S - Multiboot header and kernel entry point */
.section .multiboot
.align 4
.long 0x1BADB002                    /* Multiboot magic number */
.long 0x00000000                    /* Flags */
.long -(0x1BADB002 + 0x00000000)   /* Checksum (magic + flags + checksum = 0) */

.section .bss
.align 16
stack_bottom:
    .skip 16384                     /* 16 KB kernel stack */
stack_top:

.section .text
.global start
.extern kmain

start:
    cli                             /* Interrupts off */
    mov $stack_top, %esp            /* Set up the stack */

    /* Clear .bss so globals start at 0 */
    mov $__bss_start, %edi
    mov $__bss_end, %ecx
    sub %edi, %ecx
    xor %al, %al
    rep stosb

    call kmain                      /* Start the C kernel */

.halt:
    cli
    hlt
    jmp .halt
