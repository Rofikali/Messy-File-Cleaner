#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <sched.h>

#include "core/lf_queue.h"

static FileEvent make_event(int index)
{
    FileEvent event;
    memset(&event, 0, sizeof(event));
    (void)snprintf(event.path, sizeof(event.path), "fixture-%d.dat", index);
    event.type = FILE_CREATED;
    return event;
}

/* Defined below; use the same full-payload oracle in both FIFO tests. */
static FileEvent patterned_event(int index);

enum { CONCURRENT_EVENTS = QUEUE_SIZE * 8 + 37 };

static void *consume_events(void *arg)
{
    LFQueue *queue = arg;
    for (int i = 0; i < CONCURRENT_EVENTS; ++i)
    {
        FileEvent event;
        while (!lf_dequeue(queue, &event))
            (void)sched_yield();
        FileEvent expected = patterned_event(i);
        assert(memcmp(event.path, expected.path, sizeof(event.path)) == 0);
        assert(event.type == expected.type);
    }
    return NULL;
}

static void test_concurrent_fifo(LFQueue *queue)
{
    lf_init(queue);
    pthread_t consumer;
    assert(pthread_create(&consumer, NULL, consume_events, queue) == 0);
    for (int i = 0; i < CONCURRENT_EVENTS; ++i)
    {
        FileEvent input = patterned_event(i);
        while (!lf_enqueue(queue, &input))
            (void)sched_yield();
    }
    assert(pthread_join(consumer, NULL) == 0);
    assert(lf_is_empty(queue));
    const FileEvent sentinel = patterned_event(CONCURRENT_EVENTS);
    FileEvent unused = sentinel;
    assert(!lf_dequeue(queue, &unused));
    assert(memcmp(unused.path, sentinel.path, sizeof(unused.path)) == 0);
    assert(unused.type == sentinel.type);
}

/* Independent user-space regression: keep a nearly full ring while
 * recycling slots across multiple wraparounds. Compare all path bytes,
 * including bytes following the first NUL, and both event types. */
static FileEvent patterned_event(int index)
{
    FileEvent event = make_event(index);
    size_t length = strlen(event.path);
    for (size_t i = length + 1; i < sizeof(event.path); ++i)
        event.path[i] = (char)('A' + (index + (int)i) % 26);
    event.type = index % 2 ? FILE_FOUND : FILE_CREATED;
    return event;
}

static void test_full_ring_recycling(LFQueue *queue)
{
    const int capacity = QUEUE_SIZE - 1;
    const int cycles = QUEUE_SIZE * 3 + 17;
    int produced = 0, consumed = 0;
    lf_init(queue);
    for (; produced < capacity; ++produced)
    {
        FileEvent input = patterned_event(produced);
        assert(lf_enqueue(queue, &input));
    }
    for (int i = 0; i < cycles; ++i)
    {
        FileEvent input = patterned_event(produced);
        assert(!lf_enqueue(queue, &input));
        FileEvent expected = patterned_event(consumed++);
        FileEvent output;
        assert(lf_dequeue(queue, &output));
        assert(memcmp(output.path, expected.path, sizeof(output.path)) == 0);
        assert(output.type == expected.type);
        assert(lf_enqueue(queue, &input));
        ++produced;
    }
    while (consumed < produced)
    {
        FileEvent expected = patterned_event(consumed++);
        FileEvent output;
        assert(lf_dequeue(queue, &output));
        assert(memcmp(output.path, expected.path, sizeof(output.path)) == 0);
        assert(output.type == expected.type);
    }
    FileEvent sentinel = patterned_event(42);
    FileEvent output = sentinel;
    assert(!lf_dequeue(queue, &output));
    assert(memcmp(output.path, sentinel.path, sizeof(output.path)) == 0);
    assert(output.type == sentinel.type);
    assert(lf_is_empty(queue));
}

/* Only modify indices while the initialized ring has exclusive ownership.
 * Each invalid snapshot must refuse both transfers and retain buffer/output. */
static void test_invalid_ring_indices(LFQueue *queue)
{
    const int invalid[] = {-1, QUEUE_SIZE, INT_MIN, INT_MAX};
    const FileEvent input = patterned_event(777);
    const FileEvent sentinel = patterned_event(888);
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
    {
        for (int mode = 0; mode < 3; ++mode)
        {
            lf_init(queue);
            for (int slot = 0; slot < QUEUE_SIZE; ++slot)
                queue->buffer[slot] = patterned_event(slot);
            int head = mode == 1 ? 0 : invalid[i];
            int tail = mode == 0 ? 1 : invalid[i];
            atomic_store_explicit(&queue->head, head, memory_order_relaxed);
            atomic_store_explicit(&queue->tail, tail, memory_order_relaxed);
            FileEvent output = sentinel;
            assert(!lf_enqueue(queue, &input));
            assert(!lf_dequeue(queue, &output));
            assert(!lf_is_empty(queue));
            assert(atomic_load_explicit(&queue->head, memory_order_relaxed) == head);
            assert(atomic_load_explicit(&queue->tail, memory_order_relaxed) == tail);
            assert(memcmp(output.path, sentinel.path, sizeof(output.path)) == 0);
            assert(output.type == sentinel.type);
            for (int slot = 0; slot < QUEUE_SIZE; ++slot)
            {
                FileEvent expected = patterned_event(slot);
                assert(memcmp(queue->buffer[slot].path, expected.path, sizeof(expected.path)) == 0);
                assert(queue->buffer[slot].type == expected.type);
            }
            lf_init(queue);
            assert(lf_enqueue(queue, &input));
            assert(lf_dequeue(queue, &output));
            assert(memcmp(output.path, input.path, sizeof(output.path)) == 0);
            assert(output.type == input.type && lf_is_empty(queue));
        }
    }
}

int main(void)
{
    LFQueue queue;
    FileEvent event;
    lf_init(&queue);

    /* Invalid arguments must not consume or publish an event. */
    lf_init(NULL);
    assert(lf_is_empty(NULL));
    FileEvent invalid_argument_event = make_event(42);
    FileEvent output = make_event(99);
    assert(!lf_enqueue(NULL, &invalid_argument_event));
    assert(!lf_enqueue(&queue, NULL));
    assert(!lf_dequeue(NULL, &output));
    assert(strcmp(output.path, "fixture-99.dat") == 0);
    assert(lf_is_empty(&queue));
    assert(lf_enqueue(&queue, &invalid_argument_event));
    assert(!lf_dequeue(&queue, NULL));
    assert(!lf_enqueue(&queue, NULL));
    assert(!lf_is_empty(&queue));
    assert(lf_dequeue(&queue, &output));
    assert(strcmp(output.path, invalid_argument_event.path) == 0);
    assert(output.type == invalid_argument_event.type);

    assert(lf_is_empty(&queue));
    assert(!lf_dequeue(&queue, &event));

    for (int i = 0; i < QUEUE_SIZE - 1; i++)
    {
        FileEvent input = make_event(i);
        assert(lf_enqueue(&queue, &input));
    }

    assert(!lf_enqueue(&queue, &(FileEvent){0}));
    assert(!lf_is_empty(&queue));

    for (int i = 0; i < QUEUE_SIZE - 1; i++)
    {
        char expected[sizeof(event.path)];
        (void)snprintf(expected, sizeof(expected), "fixture-%d.dat", i);
        assert(lf_dequeue(&queue, &event));
        assert(strcmp(event.path, expected) == 0);
        assert(event.type == FILE_CREATED);
    }

    assert(lf_is_empty(&queue));
    assert(!lf_dequeue(&queue, &event));

    for (int i = 0; i < 32; i++)
    {
        FileEvent input = make_event(i + 1000);
        assert(lf_enqueue(&queue, &input));
        assert(lf_dequeue(&queue, &event));
        assert(strcmp(event.path, input.path) == 0);
    }

    test_invalid_ring_indices(&queue);
    test_full_ring_recycling(&queue);
    test_concurrent_fifo(&queue);
    puts("queue tests passed (single producer / single consumer)");
    return 0;
}
