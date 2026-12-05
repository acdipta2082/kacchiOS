/* vga.c - 80x25 VGA text-mode console
 *
 * Row 0 holds a fixed title bar. Text is written from row 1 downwards,
 * and when the screen is full everything below the title bar scrolls up.
 */
#include "vga.h"

#define VGA_MEM ((volatile unsigned short*)0xB8000)   /* Text-mode framebuffer */
#define COLS 80
#define ROWS 25
#define HEADER_COLOR 0x1F      /* White on blue */

static int row = 1;
static int col = 0;
static unsigned char color = VGA_WHITE;
static int ready = 0;

static inline void v_outb(unsigned short port, unsigned char val)
{
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

/* Move the blinking hardware cursor to (row, col) via the CRT controller. */
static void update_cursor(void)
{
    unsigned short pos = (unsigned short)(row * COLS + col);
    v_outb(0x3D4, 0x0F);
    v_outb(0x3D5, pos & 0xFF);
    v_outb(0x3D4, 0x0E);
    v_outb(0x3D5, (pos >> 8) & 0xFF);
}

/* Each cell is 2 bytes: the character in the low byte, its colour in the high byte. */
static void put_cell(int r, int c, char ch, unsigned char attr)
{
    VGA_MEM[r * COLS + c] = (unsigned short)((attr << 8) | (unsigned char)ch);
}

static void draw_header(void)
{
    const char* title = " kacchiOS v1.0  |  memory manager + process manager + scheduler";
    for (int c = 0; c < COLS; c++) {
        put_cell(0, c, ' ', HEADER_COLOR);
    }
    for (int i = 0; title[i] != '\0' && i < COLS; i++) {
        put_cell(0, i, title[i], HEADER_COLOR);
    }
}

/* Shift rows 2..24 up by one (row 0, the header, stays) and blank the last row. */
static void scroll(void)
{
    for (int r = 2; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            VGA_MEM[(r - 1) * COLS + c] = VGA_MEM[r * COLS + c];
        }
    }
    for (int c = 0; c < COLS; c++) {
        put_cell(ROWS - 1, c, ' ', VGA_WHITE);
    }
}

void vga_clear(void)
{
    for (int r = 1; r < ROWS; r++) {
        for (int c = 0; c < COLS; c++) {
            put_cell(r, c, ' ', VGA_WHITE);
        }
    }
    draw_header();
    row = 1;
    col = 0;
    update_cursor();
}

void vga_init(void)
{
    ready = 1;
    vga_clear();
}

void vga_set_color(unsigned char c)
{
    color = c;
}

void vga_putc(char ch)
{
    unsigned int flags;

    if (!ready) {
        vga_init();
    }

    /* The timer interrupt can print too (scheduler messages), so update the
     * cursor position with interrupts disabled. */
    __asm__ volatile("pushfl; popl %0; cli" : "=r"(flags) : : "memory");

    if (ch == '\n') {
        col = 0;
        row++;
    }
    else if (ch == '\r') {
        col = 0;
    }
    else if (ch == '\b') {
        if (col > 0) {
            col--;
        }
    }
    else if (ch == '\t') {
        col = (col + 4) & ~3;    /* Next multiple of 4 */
    }
    else {
        put_cell(row, col, ch, color);
        col++;
    }

    if (col >= COLS) {           /* Wrap long lines */
        col = 0;
        row++;
    }
    if (row >= ROWS) {
        scroll();
        row = ROWS - 1;
    }
    update_cursor();

    /* Restore the previous interrupt flag */
    __asm__ volatile("pushl %0; popfl" : : "r"(flags) : "memory", "cc");
}
