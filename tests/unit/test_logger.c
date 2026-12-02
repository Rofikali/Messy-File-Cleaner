#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>

#include "logging/logger.h"

enum { THREADS = 4, RECORDS = 128 };

typedef struct {
    FILE *stream;
    const char *source;
} LoggerWorker;

static void *emit_records(void *opaque)
{
    LoggerWorker *worker = opaque;
    for (unsigned int i = 0; i < RECORDS; ++i)
    {
        errno = EDOM;
        fc_log_preview(worker->stream, worker->source, "Jpeg/");
        assert(errno == EDOM);
    }
    return NULL;
}

int main(void)
{
    FILE *stream = tmpfile();
    assert(stream != NULL);
    const char source[] = {'a', '\n', '\r', '\t', '\033', '\\',
                           (char)0x80, (char)0xff, '\0'};
    const char destination[] = "D\\x0A/\n";
    errno = EAGAIN;
    fc_log_preview(stream, source, destination);
    assert(errno == EAGAIN);
    assert(fflush(stream) == 0);
    rewind(stream);
    char line[256];
    assert(fgets(line, sizeof(line), stream) != NULL);
    assert(strcmp(line, "Would move: a\\x0A\\x0D\\x09\\x1B\\x5C\\x80\\xFF -> D\\x5Cx0A/\\x0A\n") == 0);
    assert(fgetc(stream) == EOF && !ferror(stream));
    assert(fclose(stream) == 0);

    stream = tmpfile();
    assert(stream != NULL);
    const char *sources[THREADS] = {"one.jpg", "two.jpg", "three.jpg", "four.jpg"};
    pthread_t threads[THREADS];
    LoggerWorker workers[THREADS];
    for (unsigned int i = 0; i < THREADS; ++i)
    {
        workers[i].stream = stream;
        workers[i].source = sources[i];
        assert(pthread_create(&threads[i], NULL, emit_records, &workers[i]) == 0);
    }
    for (unsigned int i = 0; i < THREADS; ++i)
        assert(pthread_join(threads[i], NULL) == 0);
    assert(fflush(stream) == 0);
    rewind(stream);
    unsigned int counts[THREADS] = {0};
    while (fgets(line, sizeof(line), stream) != NULL)
    {
        unsigned int matched = 0;
        for (unsigned int i = 0; i < THREADS; ++i)
        {
            char expected[128];
            int n = snprintf(expected, sizeof(expected), "Would move: %s -> Jpeg/\n", sources[i]);
            assert(n > 0 && (size_t)n < sizeof(expected));
            if (strcmp(line, expected) == 0)
            {
                ++counts[i];
                ++matched;
            }
        }
        assert(matched == 1);
    }
    assert(feof(stream) && !ferror(stream));
    for (unsigned int i = 0; i < THREADS; ++i)
        assert(counts[i] == RECORDS);
    assert(fclose(stream) == 0);

    /* A valid stream can fail; diagnostics must not replace caller errno.
     * Linux /dev/full reports ENOSPC on a write. */
    stream = fopen("/dev/full", "w");
    assert(stream != NULL);
    assert(setvbuf(stream, NULL, _IONBF, 0) == 0);
    errno = EBUSY;
    fc_log_preview(stream, "a.jpg", "Jpeg/");
    assert(errno == EBUSY);
    assert(ferror(stream));
    (void)fclose(stream);
    puts("logger_preview=PASS escaped_bytes=1 concurrent_records=512 errno_preserved=1");
    return 0;
}
