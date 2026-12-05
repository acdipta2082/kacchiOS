/* keyboard.c - Polled console input from the PS/2 keyboard or COM1 */
#include "keyboard.h"

#define KEYMAP_LEN 58

/* US layout for scancode set 1. The array index is the scancode;
 * 0 marks keys that produce no character (Ctrl, Alt, ...). */
static const char keymap[] =
    "\0\0" "1234567890-=" "\b\0" "qwertyuiop[]" "\n\0"
    "asdfghjkl;'`" "\0\\" "zxcvbnm,./" "\0*\0 ";

/* Same layout with Shift held down. */
static const char keymap_shift[] =
    "\0\0" "!@#$%^&*()_+" "\b\0" "QWERTYUIOP{}" "\n\0"
    "ASDFGHJKL:\"~" "\0|" "ZXCVBNM<>?" "\0*\0 ";

static int shift_down = 0;

static inline unsigned char k_inb(unsigned short port)
{
    unsigned char v;
    __asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(port));
    return v;
}

char console_getc(void)
{
    for (;;) {
        /* COM1 line status: a byte typed in the host terminal is waiting */
        if (k_inb(0x3FD) & 1) {
            return (char)k_inb(0x3F8);
        }

        /* PS/2 controller status: a scancode from the QEMU window is waiting */
        if (k_inb(0x64) & 1) {
            unsigned char sc = k_inb(0x60);

            /* Track Shift: 0x2A/0x36 = left/right press, 0xAA/0xB6 = release */
            if (sc == 0x2A || sc == 0x36) { shift_down = 1; continue; }
            if (sc == 0xAA || sc == 0xB6) { shift_down = 0; continue; }
            if (sc & 0x80) { continue; }          /* Ignore other key releases */

            if (sc < KEYMAP_LEN) {
                char c = shift_down ? keymap_shift[sc] : keymap[sc];
                if (c != 0) {
                    return c;
                }
            }
        }
    }
}
