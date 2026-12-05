/* ipc.h - Message passing between processes
 *
 * Each process owns a small mailbox (a ring buffer inside its PCB).
 * Senders never wait: if the mailbox is full the send fails. Receivers
 * wait in the BLOCKED state until a message arrives.
 */
#ifndef IPC_H
#define IPC_H

#include "types.h"

#define MSG_LEN 32          /* Longest message text, including '\0' */
#define MAILBOX_SIZE 4      /* Messages a mailbox can hold */

typedef struct {
    int32_t sender;         /* PID of the sender (0 = the shell) */
    char text[MSG_LEN];
} Message;

/* Fixed-size FIFO queue of messages */
typedef struct {
    Message msgs[MAILBOX_SIZE];
    int head;               /* Next message to read */
    int tail;               /* Next free slot to write */
    int count;              /* Messages currently stored */
} Mailbox;

void mailbox_init(Mailbox* m);

/* Put a message in a process's mailbox and wake it if it is BLOCKED.
 * Returns 1 on success, 0 if the process does not exist, has terminated,
 * or its mailbox is full. */
int ipc_send(int32_t to_pid, const char* text);

/* Take the oldest message from the caller's mailbox. If it is empty, the
 * caller becomes BLOCKED until a message arrives. Returns 1 on success. */
int ipc_receive(Message* out);

#endif
