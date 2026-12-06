/* tests.h - Programs and demos */
#ifndef TESTS_H
#define TESTS_H

/* Printing */
void caption(const char* text);     /* ">>> text <<<" */
void print_hex(unsigned int n);
void print_dec(unsigned int n);

/* Programs */
void run_until_done(void);
void print_programs(void);
int  spawn_program(const char* name, int priority);

/* Demos, by shell command */
void demo_memory(void);             /* memtest */
void demo_run(void);                /* run */
void demo_aging(void);              /* demo aging */
void demo_ipc(void);                /* demo ipc */
void demo_all(void);                /* test */

#endif
