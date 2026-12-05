/* vga.h - 80x25 VGA text-mode console */
#ifndef VGA_H
#define VGA_H

/* Text colours (foreground on a black background) */
#define VGA_WHITE   0x07
#define VGA_BRIGHT  0x0F
#define VGA_GREEN   0x0A
#define VGA_CYAN    0x0B
#define VGA_RED     0x0C
#define VGA_YELLOW  0x0E

void vga_init(void);
void vga_clear(void);                       /* Clears all rows below the header */
void vga_putc(char c);
void vga_set_color(unsigned char color);    /* Colour for the next characters */

#endif
