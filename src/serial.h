/* serial.h - COM1 serial port driver
 *
 * Every character written here is also drawn on the VGA screen, so
 * serial_putc() / serial_puts() are the kernel's general print functions.
 */
#ifndef SERIAL_H
#define SERIAL_H

#include "types.h"

void serial_init(void);
void serial_putc(char c);
void serial_puts(const char* str);
char serial_getc(void);   /* Blocks until a byte arrives */

#endif
