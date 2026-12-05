/* process.c - Process table and process lifecycle
 *
 * Keeps a fixed table of 32 PCBs. A process is created READY with its own
 * stack, runs when the scheduler picks it, becomes TERMINATED when it
 * returns or is killed, and its slot and stack are freed by process_reap().
 */
#include "process.h"
#include "memory.h"
#include "scheduler.h"
#include "serial.h"

#define PRINT(s) serial_puts(s)
static void print_number(int32_t n);
static int trace_on = 0;     /* When set, set_state() prints every state change */

void process_set_trace(int on)
{
    trace_on = on;
}

static PCB process_table[MAX_PROCESSES];
static PCB* current_process = NULL;   /* Process using the CPU right now */
static int32_t next_pid = 1;
static int process_table_initialized = 0;

/* ---------- Helpers ---------- */

/* Copy a name, truncating it to NAME_LEN - 1 characters. */
static void copy_name(char* dst, const char* src)
{
    int i = 0;
    while (src != NULL && src[i] != '\0' && i < NAME_LEN - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

/* Reset a table slot to UNUSED. */
static void clear_slot(PCB* p)
{
    p->pid = -1;
    p->state = UNUSED;
    p->stack_ptr = 0;
    p->entry = NULL;
    p->stack_base = NULL;
    p->priority = DEFAULT_PRIORITY;
    p->base_priority = DEFAULT_PRIORITY;
    p->wait_ticks = 0;
    p->name[0] = '\0';
    mailbox_init(&p->mailbox);
}

static void process_table_init(void)
{
    if (process_table_initialized) {
        return;
    }
    for (int i = 0; i < MAX_PROCESSES; i++) {
        clear_slot(&process_table[i]);
    }
    next_pid = 1;
    process_table_initialized = 1;
}

/* ---------- Current process and state ---------- */
PCB* get_current_process(void)
{
    return current_process;
}

void set_current_process(PCB* p)
{
    current_process = p;
}

/* All state changes go through here so "trace on" can show them. */
void set_state(PCB* p, int32_t state)
{
    if (p == NULL) {
        return;
    }

    if (trace_on && p->state != state) {
        PRINT("[state] pid ");
        print_number(p->pid);
        PRINT(" ");
        PRINT(state_name(p->state));
        PRINT(" -> ");
        PRINT(state_name(state));
        PRINT("\n");
    }
    p->state = state;
}

/* ---------- Lookup and display ---------- */

/* Find a live (non-UNUSED) process by PID, or return NULL. */
PCB* get_process_by_pid(int32_t pid)
{
    process_table_init();
    if (pid < 0) {
        return NULL;
    }

    unsigned int flags = irq_save();
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (process_table[i].state != UNUSED && process_table[i].pid == pid) {
            irq_restore(flags);
            return &process_table[i];
        }
    }
    irq_restore(flags);
    return NULL;
}

int32_t get_pid(PCB* p)
{
    return (p != NULL) ? p->pid : -1;
}

int32_t get_state(PCB* p)
{
    return (p != NULL) ? p->state : UNUSED;
}

const char* state_name(int32_t state)
{
    if (state == CURRENT)    return "CURRENT";
    if (state == READY)      return "READY";
    if (state == TERMINATED) return "TERMINATED";
    if (state == BLOCKED)    return "BLOCKED";
    return "UNUSED";
}

static void print_number(int32_t n)
{
    char buf[12];
    int i = 0;
    if (n < 0) {
        PRINT("-");
        n = -n;
    }
    if (n == 0) {
        PRINT("0");
        return;
    }
    while (n > 0) {
        buf[i++] = '0' + (n % 10);
        n = n / 10;
    }
    while (i > 0) {
        char c[2];
        c[0] = buf[--i];
        c[1] = '\0';
        PRINT(c);
    }
}

/* Print s left-aligned in a column of the given width. */
static void pad(const char* s, int width)
{
    int len = 0;
    while (s[len] != '\0') {
        len++;
    }
    PRINT(s);
    for (int i = len; i < width; i++) {
        PRINT(" ");
    }
}

void print_process_table(void)
{
    process_table_init();
    PRINT("\n PID  NAME        STATE       PRIO\n");
    PRINT(" -----------------------------------\n");
    for (int i = 0; i < MAX_PROCESSES; i++) {
        PCB* p = &process_table[i];
        if (p->state == UNUSED) {
            continue;
        }
        PRINT(" ");
        print_number(p->pid);
        PRINT(p->pid < 10 ? "    " : "   ");
        pad(p->name, 12);
        pad(state_name(p->state), 12);
        print_number(p->priority);
        PRINT("\n");
    }
}

/* ---------- Process creation ---------- */

/* Every new process starts here (see the stack frame built in
 * process_create). It enables interrupts so the timer can preempt it,
 * calls the process's entry function and exits when that returns. */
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
    process_exit();   /* The entry function returned: the process is done */
}

/* Create a READY process that will run entry(). Returns its PCB, or
 * NULL if the table, the stack pool or the ready queue is full. */
PCB* process_create(void (*entry)(void), const char* name, int32_t priority)
{
    process_reap();
    process_table_init();

    if (entry == NULL) {
        return NULL;
    }
    if (priority < 1 || priority > MAX_PRIORITY) {
        priority = DEFAULT_PRIORITY;
    }

    unsigned int flags = irq_save();

    /* 1. Find a free table slot */
    PCB* p = NULL;
    for (int i = 0; i < MAX_PROCESSES; i++) {
        if (process_table[i].state == UNUSED) {
            p = &process_table[i];
            break;
        }
    }
    if (p == NULL) {
        irq_restore(flags);
        return NULL;
    }

    /* 2. Get a stack from the memory manager */
    void* stack = alloc_stack();
    if (stack == NULL) {
        irq_restore(flags);
        return NULL;
    }

    /* 3. Build the frame context_switch.S expects, as if the process had
     *    already been switched out once. The stack grows down from the top. */
    uint32_t* sp = (uint32_t*)((uint8_t*)stack + STACK_SIZE);
    *--sp = (uint32_t)process_exit;        /* 36(%esp): reached if the trampoline returns */
    *--sp = (uint32_t)process_trampoline;  /* 32(%esp): context_switch's ret jumps here */
    for (int i = 0; i < 8; i++) {
        *--sp = 0;                         /* 0-28(%esp): registers restored by popal */
    }

    /* 4. Fill in the PCB */
    p->pid = next_pid++;
    p->state = READY;
    p->stack_ptr = (uint32_t)sp;
    p->entry = entry;
    p->stack_base = stack;
    p->priority = priority;
    p->base_priority = priority;
    p->wait_ticks = 0;
    copy_name(p->name, name);

    /* 5. Put it in the ready queue; undo everything if that fails */
    if (!scheduler_add(p)) {
        free_stack(stack);
        clear_slot(p);
        irq_restore(flags);
        return NULL;
    }

    irq_restore(flags);
    return p;
}

/* ---------- Termination ---------- */

/* End the calling process. Its stack is still in use, so it is only marked
 * TERMINATED here; process_reap() frees it later. Never returns. */
void process_exit(void)
{
    PCB* cur = get_current_process();

    if (cur != NULL) {
        set_state(cur, TERMINATED);
    }

    scheduler_yield();

    /* Not reached: a TERMINATED process is never scheduled again */
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

/* Kill a process by PID. Returns 1 on success, 0 if no such live process. */
int process_terminate(int32_t pid)
{
    PCB* p = get_process_by_pid(pid);
    if (p == NULL || p->state == TERMINATED) {
        return 0;
    }
    if (p == get_current_process()) {
        process_exit();      /* Killing ourselves: never returns */
    }
    set_state(p, TERMINATED);  /* process_reap() frees it later */
    return 1;
}

/* ---------- Cleanup ---------- */

/* Free the stack and table slot of every TERMINATED process except the
 * one running now (its stack is still in use). */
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
            clear_slot(p);
        }
    }

    irq_restore(flags);
}

static void print_hex_p(unsigned int n)
{
    const char* h = "0123456789abcdef";
    PRINT("0x");
    for (int i = 28; i >= 0; i -= 4) {
        char c[2];
        c[0] = h[(n >> i) & 0xf];
        c[1] = '\0';
        PRINT(c);
    }
}

/* List which process owns which stack (used by the "mem" command). */
void print_process_memory(void)
{
    process_table_init();
    for (int i = 0; i < MAX_PROCESSES; i++) {
        PCB* p = &process_table[i];
        if (p->state == UNUSED) {
            continue;
        }
        PRINT("  pid ");
        print_number(p->pid);
        PRINT(p->pid < 10 ? "   " : "  ");
        pad(p->name, 10);
        PRINT("stack ");
        print_hex_p((unsigned int)p->stack_base);
        PRINT("  ");
        PRINT(state_name(p->state));
        PRINT("\n");
    }
}