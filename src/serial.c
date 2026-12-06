/* serial.c - COM1 serial port
 *
 * Output also goes to the VGA screen.
 * Reference: https://caro.su/msx/ocm_de1/16550.pdf
 */
#include "serial.h"
#include "io.h"
#include "vga.h"

#define COM1 0x3F8   /* COM1 port */

void serial_init(void) {
    outb(COM1 + 1, 0x00);    /* No interrupts */
    outb(COM1 + 3, 0x80);    /* Next: set baud rate */
    outb(COM1 + 0, 0x03);    /* 38400 baud (low byte) */
    outb(COM1 + 1, 0x00);    /* (high byte) */
    outb(COM1 + 3, 0x03);    /* 8 bits, no parity, 1 stop bit */
    outb(COM1 + 2, 0xC7);    /* Enable FIFO */
    outb(COM1 + 4, 0x0B);    /* Ready to send */
}

/* Can we send? */
static int is_transmit_empty(void) {
    return inb(COM1 + 5) & 0x20;
}

/* Print a character (screen + serial) */
void serial_putc(char c) {
    vga_putc(c);
    if (c == '\n') {
        serial_putc('\r');  /* Terminals need \r\n */
    }
    while (!is_transmit_empty());
    outb(COM1, c);
}

void serial_puts(const char* str) {
    while (*str) {
        serial_putc(*str++);
    }
}

/* Byte waiting? */
static int serial_received(void) {
    return inb(COM1 + 5) & 0x01;
}

char serial_getc(void) {
    while (!serial_received());
    return inb(COM1);
}
