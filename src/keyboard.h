/* keyboard.h - Console input */
#ifndef KEYBOARD_H
#define KEYBOARD_H

/* Wait for one character from either the PS/2 keyboard (typing in the
 * QEMU window) or the serial port (typing in the host terminal). */
char console_getc(void);

#endif
