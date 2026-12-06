/* serial.h - Serial port. serial_puts() is the main print function. */
#ifndef SERIAL_H
#define SERIAL_H

#include "types.h"

void serial_init(void);
void serial_putc(char c);
void serial_puts(const char* str);
char serial_getc(void);   /* Waits for a byte */

#endif
