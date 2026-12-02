
#include "process.h"
#include "memory.h"
#include "scheduler.h"

/* Process table */
static PCB process_table[MAX_PROCESSES];

/* Current process */
static PCB* current_process = NULL;

/* Next process ID */
static int32_t next_pid = 1;

/* Check whether process table is initialized */
static int process_table_initialized = 0;

/* Initialize all process slots */
static void process_table_init(void)
{
    if (process_table_initialized) {
        return;
    }

    for (int i = 0; i < MAX_PROCESSES; i++) {
        process_table[i].pid = -1;
        process_table[i].state = UNUSED;
        process_table[i].stack_ptr = 0;
        process_table[i].entry = NULL;
        process_table[i].stack_base = NULL;
        process_table[i].priority = DEFAULT_PRIORITY;
        process_table[i].base_priority = DEFAULT_PRIORITY;
        process_table[i].wait_ticks = 0;
    }

    next_pid = 1;
    process_table_initialized = 1;
}

/* Get the currently running process */
PCB* get_current_process(void)
{
    return current_process;
}

/* Set the currently running process */
void set_current_process(PCB* p)
{
    current_process = p;
}

/* Change the state of a process */
void set_state(PCB* p, int32_t state)
{
    if (p != NULL) {
        p->state = state;
    }
}

/* Find a process using its PID */
PCB* get_process_by_pid(int32_t pid)
{
    process_table_init();

    if (pid < 0) {
        return NULL;
    }

    unsigned int flags = irq_save();

    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (process_table[i].state != UNUSED &&
            process_table[i].pid == pid) {
            irq_restore(flags);
            return &process_table[i];
        }
    }

    irq_restore(flags);
    return NULL;
}

/* Starting point of a new process */
static void process_trampoline(void)
{
    if (scheduler_preemptive()) {
        __asm__ volatile ("sti");
    }

    PCB* cur = get_current_process();

    if (cur == NULL || cur->entry == NULL) {
        process_exit();
    }

    cur->entry();

    process_exit();
}

/* Terminate the current process */
void process_exit(void)
{
    PCB* cur = get_current_process();

    if (cur != NULL) {
        set_state(cur, TERMINATED);
    }

    scheduler_yield();

    /* This process should not run again */
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

/* Free the resources of terminated processes */
void process_reap(void)
{
    process_table_init();

    PCB* cur = get_current_process();

    unsigned int flags = irq_save();

    for (int i = 0; i < MAX_PROCESSES; i++) {
        PCB* p = &process_table[i];

        if (p->state == TERMINATED && p != cur) {

            if (p->stack_base != NULL) {
                free_stack(p->stack_base);
            }

            p->pid = -1;
            p->state = UNUSED;
            p->stack_ptr = 0;
            p->entry = NULL;
            p->stack_base = NULL;
            p->priority = DEFAULT_PRIORITY;
            p->base_priority = DEFAULT_PRIORITY;
            p->wait_ticks = 0;
        }
    }

    irq_restore(flags);
}

/*
 * Person 3's process_create() will use:
 * process_table
 * next_pid
 * process_table_init()
 * process_trampoline()
 *
 * The initial stack frame must follow context_switch.S.
 */
