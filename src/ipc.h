/* ipc.h - Message passing between processes
 *
 * Each process has a mailbox of 4 messages.
 * Send fails if the mailbox is full. Receive blocks if it is empty.
 */
#ifndef IPC_H
#define IPC_H

#include "types.h"

#define MSG_LEN 32          /* Max message length */
#define MAILBOX_SIZE 4      /* Messages per mailbox */

typedef struct {
    int32_t sender;         /* Sender PID (0 = shell) */
    char text[MSG_LEN];
} Message;

/* Ring buffer of messages */
typedef struct {
    Message msgs[MAILBOX_SIZE];
    int head;               /* Read position */
    int tail;               /* Write position */
    int count;              /* Messages stored */
} Mailbox;

void mailbox_init(Mailbox* m);

/* Send a message. Wakes the receiver if BLOCKED. Returns 1 if sent. */
int ipc_send(int32_t to_pid, const char* text);

/* Receive a message. Blocks until one arrives. Returns 1 on success. */
int ipc_receive(Message* out);

#endif
