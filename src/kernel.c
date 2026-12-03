/* kernel.c - Main kernel with null process */
#include "types.h"
#include "serial.h"
#include "string.h"
#include "memory.h"      
#include "process.h"     
#include "scheduler.h"
#include "timer.h"  

#define MAX_INPUT 128

void run_all_tests(void);   /*  from tests.c */

/* PCB for the null process */
static PCB null_pcb = { 0, CURRENT, 0, NULL, NULL,
                        DEFAULT_PRIORITY, DEFAULT_PRIORITY, 0, "null" };

void kmain(void) {
    char input[MAX_INPUT];
    int pos = 0;

    /* Initialize hardware */
    serial_init();
    memory_init();                    
    scheduler_init();
                    

    /*register the null process */
    set_current_process(&null_pcb);
    scheduler_set_idle(&null_pcb);

    /* Print welcome message */
    serial_puts("\n");
    serial_puts("========================================\n");
    serial_puts("    kacchiOS - Minimal Baremetal OS\n");
    serial_puts("========================================\n");
    serial_puts("Hello from kacchiOS!\n");
    serial_puts("Running null process...\n\n");

    run_all_tests();                  /*remove once tests pass */
    timer_init(100);        // 100 Hz timer interrupts   

    /* Main loop - the "null process" */
    while (1) {
        serial_puts("kacchiOS> ");
        pos = 0;

        /* Read input line */
        while (1) {
            char c = serial_getc();

            if (c == '\r' || c == '\n') {
                input[pos] = '\0';
                serial_puts("\n");
                break;
            }
            else if ((c == '\b' || c == 0x7F) && pos > 0) {
                pos--;
                serial_puts("\b \b");
            }
            else if (c >= 32 && c < 127 && pos < MAX_INPUT - 1) {
                input[pos++] = c;
                serial_putc(c);
            }
        }

        if (pos > 0) {
            serial_puts("You typed: ");
            serial_puts(input);
            serial_puts("\n");
        }
    }

    for (;;) {
        __asm__ volatile ("hlt");
    }
}