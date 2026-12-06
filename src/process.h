/* process.h - Processes and the PCB */
#ifndef PROCESS_H
#define PROCESS_H

#include "types.h"
#include "ipc.h"

/* Process states */
#define CURRENT 0       /* Running */
#define READY 1         /* Waiting for the CPU */
#define TERMINATED 2    /* Finished */
#define UNUSED 3        /* Free slot */
#define BLOCKED 4       /* Waiting for a message */

/* Limits */
#define MAX_PROCESSES 32
#define STACK_SIZE 4096
#define NAME_LEN 16

#define DEFAULT_PRIORITY 1
#define MAX_PRIORITY 9          /* Higher = more important */

/* Process Control Block.
 * Keep stack_ptr third: context_switch.S uses offset 8.
 */
typedef struct PCB {
    int32_t pid;
    int32_t state;
    uint32_t stack_ptr;         /* Saved stack pointer */
    void (*entry)(void);        /* Code to run */
    void* stack_base;           /* Stack from alloc_stack() */
    int32_t priority;           /* Priority (aging can raise it) */
    int32_t base_priority;      /* Starting priority */
    int32_t wait_ticks;         /* Ticks waited */
    char name[NAME_LEN];
    Mailbox mailbox;            /* Incoming messages */
} PCB;

/* Current process */
PCB* get_current_process(void);
void set_current_process(PCB* p);
void set_state(PCB* p, int32_t state);

/* Create and end */
PCB* process_create(void (*entry)(void), const char* name, int32_t priority);
int  process_terminate(int32_t pid);    /* Returns 1 on success */
void process_exit(void);                /* Never returns */
void process_reap(void);                /* Free finished processes */

/* Helpers */
PCB* get_process_by_pid(int32_t pid);
int32_t get_pid(PCB* p);
int32_t get_state(PCB* p);
const char* state_name(int32_t state);
void print_process_table(void);
void print_process_memory(void);
void process_set_trace(int on);         /* 1 = print state changes */

#endif
