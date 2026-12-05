/* ipc_test.c - Automatic test of IPC and the BLOCKED state ("demo ipc")
 *
 * A receiver waits for three messages while a sender delivers them one at
 * a time. The sender then checks that sending to a finished process fails
 * and that a mailbox rejects its 5th message.
 */
#include "types.h"
#include "serial.h"
#include "process.h"
#include "ipc.h"
#include "memory.h"
#include "timer.h"

static int receiver_pid;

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

/* Busy-wait for n timer ticks (the timer may preempt us meanwhile). */
static void wait_ticks(unsigned int n)
{
    unsigned int start = timer_ticks();
    while (timer_ticks() - start < n) { }
}

/* Waits for and prints three messages, then exits. */
static void receiver(void)
{
    Message m;

    for (int i = 0; i < 3; i++) {
        serial_puts("[IPC] receiver waiting...\n");
        ipc_receive(&m);                    /* BLOCKED until a message arrives */
        serial_puts("[IPC] receiver got from pid ");
        print_dec(m.sender);
        serial_puts(": ");
        serial_puts(m.text);
        serial_puts("\n");
    }
    serial_puts("[IPC] receiver done\n");
}

/* Stays alive without ever reading its mailbox, so the mailbox fills up. */
static void lazy(void)
{
    wait_ticks(200);
}

static void sender(void)
{
    /* Give the receiver time to block, then show it in the process table */
    wait_ticks(50);
    serial_puts("\n[IPC] states while receiver waits:\n");
    print_process_table();                  /* The receiver should be BLOCKED */

    ipc_send(receiver_pid, "hello");
    wait_ticks(20);
    ipc_send(receiver_pid, "from");
    wait_ticks(20);
    ipc_send(receiver_pid, "kacchiOS");
    wait_ticks(20);

    /* The receiver has exited by now, so this send must fail */
    serial_puts("\n[IPC] send to terminated pid: ");
    serial_puts(ipc_send(receiver_pid, "anyone?") ? "ok (unexpected)\n" : "FAILED (expected)\n");

    /* Mailboxes are bounded: the first 4 sends succeed, the 5th is rejected */
    PCB* z = process_create(lazy, "lazy", DEFAULT_PRIORITY);
    if (z != NULL) {
        for (int i = 1; i <= 5; i++) {
            int ok = ipc_send(z->pid, "x");
            serial_puts("[IPC] send #");
            print_dec(i);
            serial_puts(ok ? " ok\n" : " FAILED (mailbox full)\n");
        }
    }

    /* Let "lazy" finish, then clean up and show that nothing leaked */
    wait_ticks(250);
    process_reap();
    serial_puts("\n[IPC] test finished\n");
    print_process_table();
    memory_dump_stats();
}

/* Create the receiver and sender; they run when the scheduler is started. */
void start_ipc_test(void)
{
    serial_puts("\n[IPC] ===== IPC + BLOCKED state test =====\n");

    PCB* r = process_create(receiver, "receiver", DEFAULT_PRIORITY);
    if (r == NULL) {
        serial_puts("[IPC] could not create receiver\n");
        return;
    }
    receiver_pid = r->pid;
    process_create(sender, "sender", DEFAULT_PRIORITY);
}
