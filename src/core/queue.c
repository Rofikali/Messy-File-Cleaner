#include "core/queue.h"

/* Caller supplies an initialized mutex and owns queue lifetime.
 * Inspect ring metadata only while holding the lock. */
static int valid_indices(const EventQueue *q)
{
    return q->head >= 0 && q->head < QUEUE_SIZE &&
           q->tail >= 0 && q->tail < QUEUE_SIZE;
}

int enqueue(EventQueue *q, const FileEvent *e)
{
    if (!q || !e || pthread_mutex_lock(&q->lock) != 0)
        return 0;

    int accepted = 0;
    if (valid_indices(q))
    {
        int next = (q->tail + 1) % QUEUE_SIZE;
        if (next != q->head)
        {
            q->buffer[q->tail] = *e;
            q->tail = next;
            accepted = 1;
        }
    }
    (void)pthread_mutex_unlock(&q->lock);
    return accepted;
}

int dequeue(EventQueue *q, FileEvent *e)
{
    if (!q || !e || pthread_mutex_lock(&q->lock) != 0)
        return 0;

    int accepted = 0;
    if (valid_indices(q) && q->head != q->tail)
    {
        *e = q->buffer[q->head];
        q->head = (q->head + 1) % QUEUE_SIZE;
        accepted = 1;
    }
    (void)pthread_mutex_unlock(&q->lock);
    return accepted;
}
