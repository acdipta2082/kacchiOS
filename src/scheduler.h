/* scheduler.h - Priority round-robin scheduler
 *
 * Functions returning int return 1 on success and 0 on failure.
 */
#ifndef SCHEDULER_H
#define SCHEDULER_H

typedef struct PCB PCB;

void scheduler_init(void);
void schedule(void);                        /* Pick the next process and switch to it */
void context_switch(PCB* old, PCB* new);    /* In context_switch.S */
int scheduler_ready_count(void);            /* Processes in the ready queue */
void scheduler_set_running(int on);         /* 0 = shell mode (ticks ignored), 1 = scheduling on */

int scheduler_add(PCB* p);                  /* Mark READY and append to the ready queue */
void scheduler_set_idle(PCB* p);            /* Process to run when nothing else is READY */
void scheduler_tick(void);                  /* Called once per timer tick */
void scheduler_yield(void);                 /* Give up the CPU voluntarily (interrupt-safe) */
int scheduler_set_quantum(int ticks);       /* Fails if ticks < 1 */
int scheduler_get_quantum(void);
void scheduler_set_aging(int enabled);
int scheduler_set_priority(PCB* p, int priority);
void scheduler_enable_preemption(void);
int scheduler_preemptive(void);

/* Disable interrupts and return the previous EFLAGS, so that
 * irq_restore() can put the interrupt flag back exactly as it was. */
static inline unsigned int irq_save(void)
{
	unsigned int f;
	__asm__ volatile("pushfl; popl %0; cli" : "=r"(f) : : "memory");
	return f;
}

static inline void irq_restore(unsigned int f)
{
	__asm__ volatile("pushl %0; popfl" : : "r"(f) : "memory", "cc");
}

#endif
