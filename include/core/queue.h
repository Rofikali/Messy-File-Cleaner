// ./include/core/queue.h
// include/core/queue.h

#ifndef QUEUE_H
#define QUEUE_H

#include <pthread.h>
#include "event.h"

#define QUEUE_SIZE 1024

typedef struct
{
    FileEvent buffer[QUEUE_SIZE];
    int head, tail;
    pthread_mutex_t lock;
} EventQueue;

/* Caller initializes a normal non-robust mutex and ring indices, and keeps
 * the queue alive. Return 1 for transfer, 0 for full/empty, null arguments,
 * invalid indices or failed lock acquisition. Rejected dequeue leaves output
 * unchanged. No validation of uninitialized mutexes or arbitrary pointers. */
int enqueue(EventQueue *q, const FileEvent *e);
int dequeue(EventQueue *q, FileEvent *e);

#endif // QUEUE_H
