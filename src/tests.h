/* tests.h - Spawnable programs, demos and shared print helpers */
#ifndef TESTS_H
#define TESTS_H

/* Output helpers */
void caption(const char* text);     /* Highlighted ">>> text <<<" heading */
void print_hex(unsigned int n);
void print_dec(unsigned int n);

/* Programs */
void run_until_done(void);          /* Run READY processes until none are left */
void print_programs(void);
int  spawn_program(const char* name, int priority);

/* Demos behind the shell commands */
void demo_memory(void);             /* memtest */
void demo_run(void);                /* run */
void demo_aging(void);              /* demo aging */
void demo_ipc(void);                /* demo ipc */
void demo_all(void);                /* test */

#endif
