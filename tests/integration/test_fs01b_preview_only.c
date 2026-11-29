#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "mover/mover.h"

#ifdef FC_TESTING
static int probe_calls;
static int retirement_probe(int dirfd, const char *name)
{
    (void)dirfd;
    (void)name;
    ++probe_calls;
    return 0;
}
#endif

int main(void)
{
    char root[] = "/tmp/fc-preview-only-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char src[PATH_MAX], dest[PATH_MAX], unrelated[PATH_MAX], missing[PATH_MAX];
    assert(snprintf(src, sizeof src, "%s/source", root) > 0);
    assert(snprintf(dest, sizeof dest, "%s/dest", root) > 0);
    assert(snprintf(unrelated, sizeof unrelated, "%s/dest/source", root) > 0);
    assert(snprintf(missing, sizeof missing, "%s/missing", root) > 0);
    assert(mkdir(dest, 0700) == 0);
    FILE *f = fopen(src, "w");
    assert(f && fputs("source", f) >= 0 && fclose(f) == 0);
    f = fopen(unrelated, "w");
    assert(f && fputs("unrelated", f) >= 0 && fclose(f) == 0);
    struct stat a, b, after;
    assert(stat(src, &a) == 0 && stat(unrelated, &b) == 0);
    MoveJournal journal = {0};
    char journal_path[PATH_MAX];
    assert(snprintf(journal_path, sizeof journal_path, "%s/journal", root) > 0);
    assert(journal_open(&journal, journal_path) == 0);
    struct stat journal_before;
    assert(stat(journal_path, &journal_before) == 0);
#ifdef FC_TESTING
    fc_test_mover_set_retire_probe(retirement_probe);
#endif
    MoveResult result;
    memset(&result, 0x41, sizeof result);
    assert(move_file(src, missing) == -1 && errno == EPERM);
    assert(move_file_journaled(src, dest, &journal, &result) == -1 && errno == EPERM);
    assert(move_file_journaled(src, dest, &journal, &result) == -1 && errno == EPERM);
#ifdef FC_TESTING
    assert(probe_calls == 0);
    fc_test_mover_set_retire_probe(NULL);
#endif
    assert(journal_close(&journal) == 0);
    assert(stat(journal_path, &after) == 0 && after.st_size == journal_before.st_size && after.st_ino == journal_before.st_ino);
    assert(result.error_code == EPERM && result.destination[0] == '\0');
    assert(stat(missing, &after) == -1 && errno == ENOENT);
    assert(stat(src, &after) == 0 && after.st_ino == a.st_ino && after.st_dev == a.st_dev && after.st_size == a.st_size);
    assert(stat(unrelated, &after) == 0 && after.st_ino == b.st_ino && after.st_dev == b.st_dev && after.st_size == b.st_size);
    char buf[32] = {0};
    f = fopen(src, "r");
    assert(f && fread(buf, 1, sizeof buf, f) == 6 && fclose(f) == 0 && strcmp(buf, "source") == 0);
    memset(buf, 0, sizeof buf);
    f = fopen(unrelated, "r");
    assert(f && fread(buf, 1, sizeof buf, f) == 9 && fclose(f) == 0 && strcmp(buf, "unrelated") == 0);
    assert(unlink(src) == 0 && unlink(unrelated) == 0);
    assert(unlink(journal_path) == 0);
    assert(rmdir(dest) == 0 && rmdir(root) == 0);
    return 0;
}
