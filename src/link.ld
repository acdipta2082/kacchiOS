/* link.ld - Linker script (kernel at 1 MB) */
OUTPUT_FORMAT(elf32-i386)
ENTRY(start)

SECTIONS {
    . = 1M;

    .text : {
        *(.multiboot)    /* Multiboot header must be first */
        *(.text*)
        *(.rodata*)
    }

    .data : {
        *(.data*)
    }

    .bss : {
        __bss_start = .; /* boot.S clears this range */
        *(COMMON)
        *(.bss*)
        __bss_end = .;
    }

    . = ALIGN(4096);
    __kernel_end = .;
}
