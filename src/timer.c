/* timer.c - PIT timer interrupt that drives preemptive scheduling
 *
 * Sets up a minimal IDT with a single entry (vector 32, IRQ0), remaps the
 * PIC so IRQ0 lands there, and programs PIT channel 0 to fire at the
 * requested rate. Each tick calls scheduler_tick().
 */
#include "timer.h"
#include "scheduler.h"

/* One 8-byte IDT gate descriptor */
struct idt_entry
{
	unsigned short base_lo;    /* Handler address, bits 0-15 */
	unsigned short sel;        /* Code segment selector */
	unsigned char zero;
	unsigned char flags;       /* Type and attributes */
	unsigned short base_hi;    /* Handler address, bits 16-31 */
} __attribute__((packed));

/* Operand of the lidt instruction */
struct idt_ptr
{
	unsigned short limit;
	unsigned int base;
} __attribute__((packed));

static struct idt_entry idt[256];
static struct idt_ptr idtp;
static volatile unsigned int ticks = 0;

extern void timer_isr_stub(void);

/* Interrupt entry point: save all general registers, run the C handler,
 * restore them and return from the interrupt. */
__asm__(
	".global timer_isr_stub\n"
	"timer_isr_stub:\n"
	"	pushal\n"
	"	cld\n"
	"	call timer_handler\n"
	"	popal\n"
	"	iret\n"
);

static inline void t_outb(unsigned short port, unsigned char val)
{
	__asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

void timer_handler(void)
{
	ticks++;
	t_outb(0x20, 0x20);     /* Acknowledge the PIC now: scheduler_tick() may switch to another process */
	scheduler_tick();
}

unsigned int timer_ticks(void)
{
	return ticks;
}

void timer_init(int hz)
{
	unsigned short cs;
	__asm__ volatile("movw %%cs, %0" : "=r"(cs));   /* Reuse the code segment set up by the bootloader */

	for (int i = 0; i < 256; i++)
	{
		idt[i].base_lo = 0;
		idt[i].sel = 0;
		idt[i].zero = 0;
		idt[i].flags = 0;
		idt[i].base_hi = 0;
	}

	unsigned int addr = (unsigned int)timer_isr_stub;
	idt[32].base_lo = addr & 0xFFFF;
	idt[32].sel = cs;
	idt[32].zero = 0;
	idt[32].flags = 0x8E;                  /* Present, ring 0, 32-bit interrupt gate */
	idt[32].base_hi = (addr >> 16) & 0xFFFF;

	idtp.limit = sizeof(idt) - 1;
	idtp.base = (unsigned int)idt;
	__asm__ volatile("lidt %0" : : "m"(idtp));

	/* Remap the master/slave PICs to vectors 32-47 (ICW1-ICW4), then mask
	 * every IRQ except IRQ0, the timer. */
	t_outb(0x20, 0x11); t_outb(0xA0, 0x11);
	t_outb(0x21, 0x20); t_outb(0xA1, 0x28);
	t_outb(0x21, 0x04); t_outb(0xA1, 0x02);
	t_outb(0x21, 0x01); t_outb(0xA1, 0x01);
	t_outb(0x21, 0xFE); t_outb(0xA1, 0xFF);

	/* PIT channel 0, square-wave mode; its input clock is 1.193182 MHz */
	unsigned int divisor = 1193182 / hz;
	t_outb(0x43, 0x36);
	t_outb(0x40, divisor & 0xFF);
	t_outb(0x40, (divisor >> 8) & 0xFF);

	scheduler_enable_preemption();
	__asm__ volatile("sti");
}
