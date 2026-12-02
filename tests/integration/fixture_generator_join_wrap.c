/* Test-only Linux linker fault fixture; never linked into create-files. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

int __real_pthread_create(pthread_t *, const pthread_attr_t *,
                          void *(*)(void *), void *);
int __real_pthread_join(pthread_t, void **);
void __real_free(void *);
int __real_close(int);

static unsigned int create_calls;
static unsigned int join_calls;
static atomic_int join_failed;

static int scenario_is(const char *name)
{
    const char *value = getenv("FC_GENERATOR_JOIN_FIXTURE");
    return value != NULL && strcmp(value, name) == 0;
}

/* All created threads remain live without touching fixture resources.
 * Only the disposable child process can terminate these threads. */
static void *hold_worker(void *arg)
{
    (void)arg;
    const struct timespec delay = {.tv_sec = 0, .tv_nsec = 1000000};
    for (;;)
        (void)nanosleep(&delay, NULL);
    return NULL;
}

int __wrap_pthread_create(pthread_t *thread, const pthread_attr_t *attr,
                          void *(*start)(void *), void *arg)
{
    ++create_calls;
    if (scenario_is("startup") && create_calls == 2U)
    {
        fputs("fixture: create EAGAIN\n", stderr);
        return EAGAIN;
    }
    if (scenario_is("join"))
        return __real_pthread_create(thread, attr, hold_worker, NULL);
    return __real_pthread_create(thread, attr, start, arg);
}

int __wrap_pthread_join(pthread_t thread, void **result)
{
    ++join_calls;
    if (scenario_is("join"))
    {
        if (join_calls != 1U)
        {
            fputs("fixture: unexpected join retry\n", stderr);
            _Exit(99);
        }
        atomic_store(&join_failed, 1);
        fputs("fixture: live join EINVAL\n", stderr);
        return EINVAL;
    }
    int rc = __real_pthread_join(thread, result);
    if (rc == 0 && scenario_is("startup"))
        fputs("fixture: partial startup worker joined\n", stderr);
    return rc;
}

void __wrap_free(void *ptr)
{
    if (atomic_load(&join_failed))
    {
        fputs("fixture: unsafe free after unconfirmed join\n", stderr);
        _Exit(99);
    }
    __real_free(ptr);
}

int __wrap_close(int fd)
{
    if (atomic_load(&join_failed))
    {
        fputs("fixture: unsafe close after unconfirmed join\n", stderr);
        _Exit(99);
    }
    return __real_close(fd);
}
