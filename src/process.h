
#ifndef PROCESS_H
#define PROCESS_H

#include "types.h"

/* Process states */
#define CURRENT 0
#define READY 1
#define TERMINATED 2
#define UNUSED 3

/* Process configuration */
#define MAX_PROCESSES 32
#define STACK_SIZE 4096

#define DEFAULT_PRIORITY 1
#define MAX_PRIORITY 9

/* Process Control Block */
typedef struct PCB {
    int32_t pid;
    int32_t state;
    uint32_t stack_ptr;
    void (*entry)(void);
    void* stack_base;
    int32_t priority;
    int32_t base_priority;
    int32_t wait_ticks;
} PCB;

/* Current process functions */
PCB* get_current_process(void);
void set_current_process(PCB* p);
void set_state(PCB* p, int32_t state);

/* Process management functions */
PCB* get_process_by_pid(int32_t pid);
void process_exit(void);
void process_reap(void);

#endif
