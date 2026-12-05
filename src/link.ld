/* link.ld - Linker script: load the kernel at 1 MB */
OUTPUT_FORMAT(elf32-i386)
ENTRY(start)

SECTIONS {
    . = 1M;

    .text : {
        *(.multiboot)    /* Must come first: the bootloader looks in the first 8 KB */
        *(.text*)
        *(.rodata*)
    }

    .data : {
        *(.data*)
    }

    .bss : {
        __bss_start = .; /* boot.S zeroes everything between these two symbols */
        *(COMMON)
        *(.bss*)
        __bss_end = .;
    }

    /* First page-aligned address after the kernel image */
    . = ALIGN(4096);
    __kernel_end = .;
}
