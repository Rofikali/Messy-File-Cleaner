/* Linux test executable only. No real invalid pthread identifier is used. */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "config/config.h"

int __real_pthread_create(pthread_t *, const pthread_attr_t *,
                          void *(*)(void *), void *);
int __real_pthread_join(pthread_t, void **);
void __real_free_config(Config *);

static unsigned int create_calls;
static unsigned int join_calls;

static int scenario_is(const char *name)
{
    const char *scenario = getenv("FC_CLI_JOIN_FIXTURE");
    return scenario != NULL && strcmp(scenario, name) == 0;
}

static void *fixture_watcher_complete(void *arg)
{
    (void)arg;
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
    if (scenario_is("daemon-worker") && create_calls == 3U)
    {
        fputs("fixture: substitute terminating watcher\n", stderr);
        return __real_pthread_create(thread, attr, fixture_watcher_complete, arg);
    }
    return __real_pthread_create(thread, attr, start, arg);
}

int __wrap_pthread_join(pthread_t thread, void **result)
{
    ++join_calls;
    if ((join_calls == 1U &&
         (scenario_is("startup") || scenario_is("batch") ||
          scenario_is("watcher"))) ||
        (join_calls == 2U && scenario_is("daemon-worker")))
    {
        fputs("fixture: join EINVAL\n", stderr);
        return EINVAL;
    }
    return __real_pthread_join(thread, result);
}

void __wrap_free_config(Config *cfg)
{
    fputs("fixture: free_config\n", stderr);
    __real_free_config(cfg);
}
