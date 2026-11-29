#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "mover/mover.h"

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
    MoveResult result;
    memset(&result, 0x41, sizeof result);
    assert(move_file(src, missing) == -1 && errno == EPERM);
    assert(move_file_journaled(src, dest, NULL, &result) == -1 && errno == EPERM);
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
    assert(rmdir(dest) == 0 && rmdir(root) == 0);
    return 0;
}
