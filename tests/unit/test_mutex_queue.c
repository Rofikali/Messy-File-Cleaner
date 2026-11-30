#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "core/queue.h"

static EventQueue queue;

/* An error-checking, non-robust mutex rejects self-locking with EDEADLK.
 * The caller must still own its original lock after each failed transfer. */
static void test_lock_failure(void)
{
    pthread_mutexattr_t attr;
    FileEvent input = { .path = "held-event", .type = FILE_CREATED };
    FileEvent sentinel = { .path = "unchanged", .type = FILE_FOUND };
    FileEvent output = sentinel;
    assert(pthread_mutexattr_init(&attr) == 0);
    assert(pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_ERRORCHECK) == 0);
    assert(pthread_mutex_init(&queue.lock, &attr) == 0);
    assert(pthread_mutexattr_destroy(&attr) == 0);
    queue.head = queue.tail = 0;
    assert(enqueue(&queue, &input));
    assert(pthread_mutex_lock(&queue.lock) == 0);
    assert(pthread_mutex_lock(&queue.lock) == EDEADLK);
    assert(!enqueue(&queue, &sentinel));
    assert(pthread_mutex_lock(&queue.lock) == EDEADLK);
    assert(!dequeue(&queue, &output));
    assert(pthread_mutex_lock(&queue.lock) == EDEADLK);
    assert(queue.head == 0 && queue.tail == 1);
    assert(strcmp(output.path, sentinel.path) == 0 && output.type == sentinel.type);
    assert(pthread_mutex_unlock(&queue.lock) == 0);
    assert(dequeue(&queue, &output));
    assert(strcmp(output.path, input.path) == 0 && output.type == input.type);
    assert(!dequeue(&queue, &output));
    assert(enqueue(&queue, &sentinel));
    assert(dequeue(&queue, &output));
    assert(strcmp(output.path, sentinel.path) == 0 && output.type == sentinel.type);
    assert(pthread_mutex_destroy(&queue.lock) == 0);
}

int main(void)
{
    FileEvent input = { .path = "fixture.dat", .type = FILE_CREATED };
    FileEvent sentinel = { .path = "unchanged", .type = FILE_FOUND };
    FileEvent output = sentinel;
    assert(pthread_mutex_init(&queue.lock, NULL) == 0);
    assert(!enqueue(NULL, &input));
    assert(!enqueue(&queue, NULL));
    assert(!dequeue(NULL, &output));
    assert(!dequeue(&queue, NULL));
    assert(!dequeue(&queue, &output));
    assert(strcmp(output.path, sentinel.path) == 0 && output.type == sentinel.type);
    assert(queue.head == 0 && queue.tail == 0);

    /* Corrupt indices only with exclusive test ownership. */
    const int invalid[] = { -1, QUEUE_SIZE };
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
    {
        queue.head = invalid[i];
        queue.tail = 0;
        assert(!enqueue(&queue, &input));
        assert(!dequeue(&queue, &output));
        assert(queue.head == invalid[i] && queue.tail == 0);
        assert(strcmp(output.path, sentinel.path) == 0 && output.type == sentinel.type);
        queue.head = 0;
        queue.tail = invalid[i];
        assert(!enqueue(&queue, &input));
        assert(!dequeue(&queue, &output));
        assert(queue.head == 0 && queue.tail == invalid[i]);
        assert(strcmp(output.path, sentinel.path) == 0 && output.type == sentinel.type);
    }
    queue.head = 0;
    queue.tail = 0;
    /* Exact bounded FIFO, full rejection, and ring wraparound. */
    for (int i = 0; i < QUEUE_SIZE - 1; ++i)
    {
        int n = snprintf(input.path, sizeof(input.path), "fixture-%d.dat", i);
        assert(n > 0 && (size_t)n < sizeof(input.path));
        input.type = i % 2 ? FILE_FOUND : FILE_CREATED;
        assert(enqueue(&queue, &input));
    }
    assert(!enqueue(&queue, &sentinel));
    assert(!dequeue(&queue, NULL));
    for (int i = 0; i < QUEUE_SIZE - 1; ++i)
    {
        assert(dequeue(&queue, &output));
        char expected[sizeof(output.path)];
        int n = snprintf(expected, sizeof(expected), "fixture-%d.dat", i);
        assert(n > 0 && (size_t)n < sizeof(expected));
        assert(strcmp(output.path, expected) == 0);
        assert(output.type == (i % 2 ? FILE_FOUND : FILE_CREATED));
    }
    assert(!dequeue(&queue, &output));
    assert(queue.head == QUEUE_SIZE - 1 && queue.tail == QUEUE_SIZE - 1);
    assert(enqueue(&queue, &sentinel));
    assert(queue.tail == 0);
    assert(dequeue(&queue, &output));
    assert(queue.head == 0);
    assert(strcmp(output.path, sentinel.path) == 0 && output.type == sentinel.type);
    assert(pthread_mutex_destroy(&queue.lock) == 0);
    test_lock_failure();
    return 0;
}
