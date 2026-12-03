/* tests.c - kacchiOS test harness */
#include "types.h"
#include "serial.h"
#include "memory.h"
#include "process.h"
#include "scheduler.h"
#include "timer.h"
void start_ipc_test(void);
static void print_hex(unsigned int n)
{
    const char* h = "0123456789abcdef";
    serial_puts("0x");
    for (int i = 28; i >= 0; i -= 4) {
        char c[2];
        c[0] = h[(n >> i) & 0xf];
        c[1] = '\0';
        serial_puts(c);
    }
}

static void print_dec(unsigned int n)
{
    char buf[12];
    int i = 0;
    if (n == 0) {
        serial_puts("0");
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
        serial_puts(c);
    }
}

/* ---------- MEMORY ---------- */
static void test_memory(void)
{
    serial_puts("\n[MEM] heap alloc/free/reuse\n");

    void* a = kmalloc(64);
    void* b = kmalloc(128);
    void* c = kmalloc(64);

    serial_puts("a="); print_hex((unsigned int)a);
    serial_puts(" b="); print_hex((unsigned int)b);
    serial_puts(" c="); print_hex((unsigned int)c);
    serial_puts("\n");

    kfree(b);
    void* d = kmalloc(100);              /* should fit in b's hole */
    serial_puts("d="); print_hex((unsigned int)d);
    if (d == b) serial_puts("  PASS (hole reused)\n");
    else        serial_puts("  CHECK (not reused)\n");

    kfree(a);
    kfree(c);
    kfree(d);
    void* e = kmalloc(200);              /* needs coalescing to fit at a */
    serial_puts("e="); print_hex((unsigned int)e);
    if (e == a) serial_puts("  PASS (coalesced)\n");
    else        serial_puts("  CHECK\n");
    kfree(e);

    memory_dump_stats();
}

/* ---------- ROUND ROBIN WORKERS ---------- */
#define WORK_PER_LETTER 3000000   /* tune: one quantum should print ~2-3 letters */

static volatile unsigned int cnt[3];

static void worker(int id, char tag)
{
    int printed = 0;
    while (printed < 15) {
        cnt[id]++;
        if (cnt[id] % WORK_PER_LETTER == 0) {
            char s[2];
            s[0] = tag;
            s[1] = '\0';
            serial_puts(s);
            printed++;
        }
    }
}

static void procA(void) { worker(0, 'A'); }
static void procB(void) { worker(1, 'B'); }
static void procC(void) { worker(2, 'C'); }

static void short_lived(void)
{
    serial_puts("\n[PROC] short-lived running, exiting\n");
    process_exit();
}

static void wait_ticks(unsigned int n)
{
    unsigned int start = timer_ticks();
    while (timer_ticks() - start < n) { }
}

/* ---------- AGING TEST ---------- */
static unsigned int phase_start;
static int phase_aging;

static void start_phase(int aging_on);

/* HI: priority 5, runs for 200 ticks and prints H every 5 ticks */
static void hi_proc(void)
{
    unsigned int last = timer_ticks();
    while (timer_ticks() - phase_start < 200) {
        if (timer_ticks() - last >= 5) {
            last = timer_ticks();
            serial_puts("H");
        }
    }
}

/* LO: priority 1, prints l once per tick, 5 times */
static void lo_proc(void)
{
    int first = 1;
    int printed = 0;
    unsigned int last = timer_ticks();

    while (printed < 5) {
        if (timer_ticks() != last) {
            last = timer_ticks();
            if (first) {
                serial_puts("\n[AGING] LO first ran at tick ");
                print_dec(last - phase_start);
                serial_puts("\n");
                first = 0;
            }
            serial_puts("l");
            printed++;
        }
    }

    serial_puts("\n[AGING] LO done at tick ");
    print_dec(timer_ticks() - phase_start);
    serial_puts("\n");

    if (phase_aging == 0) {
        start_phase(1);              /* now run the same thing with aging ON */
    } else {
        serial_puts("\n[AGING] test finished\n");
        start_ipc_test();
    }
}

static void start_phase(int aging_on)
{
    phase_aging = aging_on;
    scheduler_set_aging(aging_on);

    serial_puts("\n\n[AGING] ===== phase: aging ");
    serial_puts(aging_on ? "ON" : "OFF");
    serial_puts(" =====\n");

    phase_start = timer_ticks();
    process_create(hi_proc, "HI", 5);
    process_create(lo_proc, "LO", 1);
}

/* ---------- REPORTER (runs the rounds, then the aging test) ---------- */
static void reporter(void)
{
    /* ---- round 1: default quantum ---- */
    wait_ticks(300);
    serial_puts("\n[PROC] states after round 1:\n");
    print_process_table();

    process_reap();
    serial_puts("\n[PROC] after reap:\n");
    print_process_table();
    memory_dump_stats();

    /* ---- round 2: quantum = 1 ---- */
    serial_puts("\n[SCHED] quantum 3 -> 1\n");
    scheduler_set_quantum(1);
    process_create(procA, "A2", DEFAULT_PRIORITY);
    process_create(procB, "B2", DEFAULT_PRIORITY);
    process_create(procC, "C2", DEFAULT_PRIORITY);

    wait_ticks(300);
    serial_puts("\n[PROC] states after round 2:\n");
    print_process_table();
    scheduler_set_quantum(3);

    /* ---- round 3: aging test ---- */
    start_phase(0);      /* LO's last act starts phase 1 (aging ON) */
}

static void test_processes(void)
{
    serial_puts("\n[PROC] creating A, B, C, short, reporter\n");
    process_create(procA, "A", DEFAULT_PRIORITY);
    process_create(procB, "B", DEFAULT_PRIORITY);
    process_create(procC, "C", DEFAULT_PRIORITY);
    process_create(short_lived, "short", DEFAULT_PRIORITY);
    process_create(reporter, "reporter", DEFAULT_PRIORITY);
    print_process_table();
}

void run_all_tests(void)
{
    test_memory();
    test_processes();
}