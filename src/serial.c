/* serial.c - COM1 serial port driver (16550 UART)
 *
 * When QEMU runs with "-serial stdio", whatever is typed in the host
 * terminal arrives on the emulated COM1 port, and whatever the kernel
 * writes to COM1 appears in that terminal. Output is mirrored to the VGA
 * screen as well, so the same text shows in both places.
 *
 * UART reference: https://caro.su/msx/ocm_de1/16550.pdf
 */
#include "serial.h"
#include "io.h"
#include "vga.h"

#define COM1 0x3F8   /* I/O port base address for COM1 */

void serial_init(void) {
    outb(COM1 + 1, 0x00);    /* Disable UART interrupts (we poll) */
    outb(COM1 + 3, 0x80);    /* Set DLAB so the next two writes set the baud rate */
    outb(COM1 + 0, 0x03);    /* Divisor low byte: 3 -> 38400 baud */
    outb(COM1 + 1, 0x00);    /* Divisor high byte */
    outb(COM1 + 3, 0x03);    /* 8 data bits, no parity, 1 stop bit; clears DLAB */
    outb(COM1 + 2, 0xC7);    /* Enable and clear FIFOs, 14-byte threshold */
    outb(COM1 + 4, 0x0B);    /* Set DTR, RTS and OUT2 */
}

/* Line status bit 5: the transmit holding register is empty. */
static int is_transmit_empty(void) {
    return inb(COM1 + 5) & 0x20;
}

/* Print one character on the VGA screen and send it over COM1. */
void serial_putc(char c) {
    vga_putc(c);
    if (c == '\n') {
        serial_putc('\r');  /* Terminals expect CR+LF for a new line */
    }
    while (!is_transmit_empty());
    outb(COM1, c);
}

void serial_puts(const char* str) {
    while (*str) {
        serial_putc(*str++);
    }
}

/* Line status bit 0: a received byte is waiting. */
static int serial_received(void) {
    return inb(COM1 + 5) & 0x01;
}

char serial_getc(void) {
    while (!serial_received());
    return inb(COM1);
}
