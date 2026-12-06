/* scheduler.h - Scheduler (int functions return 1 = ok, 0 = fail) */
#ifndef SCHEDULER_H
#define SCHEDULER_H

typedef struct PCB PCB;

void scheduler_init(void);
void schedule(void);                        /* Switch to the next process */
void context_switch(PCB* old, PCB* new);    /* In context_switch.S */
int scheduler_ready_count(void);            /* Ready queue length */
void scheduler_set_running(int on);         /* 1 = on, 0 = off */

int scheduler_add(PCB* p);                  /* Add to the ready queue */
void scheduler_set_idle(PCB* p);            /* Set the idle process */
void scheduler_tick(void);                  /* Called every tick */
void scheduler_yield(void);                 /* Give up the CPU */
int scheduler_set_quantum(int ticks);       /* Ticks must be >= 1 */
int scheduler_get_quantum(void);
void scheduler_set_aging(int enabled);
int scheduler_set_priority(PCB* p, int priority);
void scheduler_enable_preemption(void);
int scheduler_preemptive(void);

/* Interrupts off; irq_restore() undoes it */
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
