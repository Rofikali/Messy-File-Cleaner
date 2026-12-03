#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/resource.h>
#include <sys/wait.h>
#include <unistd.h>
#include "scanner/scanner.h"
#include "utils/root_path.h"

static char found[8][PATH_MAX];
static size_t found_count;
static atomic_int callback_stop;

static int collect(const char *path)
{
    assert(found_count < 8);
    int n = snprintf(found[found_count], sizeof(found[found_count]), "%s", path);
    assert(n > 0 && (size_t)n < sizeof(found[found_count]));
    found_count++;
    return 0;
}

static int fail_after_one(const char *path)
{
    (void)path;
    found_count++;
    errno = ECANCELED;
    return -1;
}

static int fail_without_errno(const char *path)
{
    (void)path;
    found_count++;
    errno = 0;
    return -1;
}

static int cancel_after_one(const char *path)
{
    (void)path;
    found_count++;
    atomic_store(&callback_stop, SIGTERM);
    return 0;
}

static int fail_with_permission_error(const char *path)
{
    (void)path;
    found_count++;
    errno = EPERM;
    return -1;
}

static void write_file(const char *path)
{
    FILE *fp = fopen(path, "w");
    assert(fp != NULL);
    assert(fputs("fixture\n", fp) >= 0);
    assert(fclose(fp) == 0);
}

/* Linux test-only descriptor inventory; includes the inventory's own fd
 * consistently before and after each synchronous scan. */
static size_t count_open_fds(void)
{
    DIR *directory = opendir("/proc/self/fd");
    assert(directory != NULL);
    size_t count = 0;
    struct dirent *entry;
    errno = 0;
    while ((entry = readdir(directory)) != NULL)
    {
        if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
            ++count;
    }
    assert(errno == 0);
    assert(closedir(directory) == 0);
    return count;
}

/* Exercise a real per-process descriptor limit without changing the parent
 * or system limit. Fill at most 32 slots in a disposable child process. */
static void test_real_descriptor_limit(const char *root)
{
    pid_t child = fork();
    assert(child >= 0);
    if (child == 0)
    {
        size_t before = count_open_fds();
        struct rlimit original;
        assert(getrlimit(RLIMIT_NOFILE, &original) == 0);
        struct rlimit limited = original;
        if (limited.rlim_cur > 32)
            limited.rlim_cur = 32;
        assert(setrlimit(RLIMIT_NOFILE, &limited) == 0);

        int held[32];
        size_t count = 0;
        while (count < sizeof(held) / sizeof(held[0]))
        {
            int fd = open("/dev/null", O_RDONLY | O_CLOEXEC);
            if (fd < 0)
            {
                assert(errno == EMFILE);
                break;
            }
            held[count++] = fd;
        }
        assert(count >= 4);
        /* Free exactly four slots; the deep tree needs more than four
         * simultaneous directory descriptors. */
        for (int i = 0; i < 4; ++i)
            assert(close(held[--count]) == 0);

        found_count = 0;
        errno = 0;
        assert(scan_directory(root, collect, NULL) == -1);
        assert(errno == EMFILE);
        while (count > 0)
            assert(close(held[--count]) == 0);
        assert(setrlimit(RLIMIT_NOFILE, &original) == 0);
        assert(count_open_fds() == before);

        found_count = 0;
        assert(scan_directory(root, collect, NULL) == 0);
        assert(found_count == 3);
        assert(count_open_fds() == before);
        _exit(0);
    }

    int status;
    pid_t waited;
    do
    {
        waited = waitpid(child, &status, 0);
    } while (waited < 0 && errno == EINTR);
    assert(waited == child);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
}

static void test_root_path_copy(void)
{
    const struct { const char *input; const char *expected; } cases[] = {
        {"/", "/"}, {"///", "/"}, {"/tmp///", "/tmp"},
        {"relative///", "relative"}, {"a//b///", "a//b"},
        {"a/./", "a/."}, {"../", ".."}, {".", "."},
        {"a\\b/", "a\\b"}, {"a b/", "a b"}
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        char *copy = fc_copy_root_path(cases[i].input);
        assert(copy != NULL);
        assert(strcmp(copy, cases[i].expected) == 0);
        assert(copy != cases[i].input);
        free(copy);
    }
    char original[] = "mutable///";
    char *copy = fc_copy_root_path(original);
    assert(copy != NULL && strcmp(copy, "mutable") == 0);
    assert(strcmp(original, "mutable///") == 0);
    original[0] = 'M';
    assert(strcmp(copy, "mutable") == 0);
    free(copy);
    errno = 0;
    assert(fc_copy_root_path(NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert(fc_copy_root_path("") == NULL && errno == EINVAL);
}

static void test_path_join(void)
{
    const struct { const char *parent; const char *name; const char *expected; } cases[] = {
        {"/", "child", "/child"},
        {"/tmp", "file", "/tmp/file"},
        {"/tmp/", "file", "/tmp/file"},
        {"relative", "child", "relative/child"},
        {"a//b", "c d", "a//b/c d"},
        {"a/", "b\\c", "a/b\\c"}
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        char *joined = fc_join_path(cases[i].parent, cases[i].name);
        assert(joined != NULL);
        assert(strcmp(joined, cases[i].expected) == 0);
        free(joined);
    }
    char parent[] = "parent";
    char name[] = "name";
    char *joined = fc_join_path(parent, name);
    assert(joined != NULL);
    parent[0] = 'P';
    name[0] = 'N';
    assert(strcmp(joined, "parent/name") == 0);
    free(joined);
    errno = 0;
    assert(fc_join_path(NULL, "name") == NULL && errno == EINVAL);
    errno = 0;
    assert(fc_join_path("", "name") == NULL && errno == EINVAL);
    errno = 0;
    assert(fc_join_path("parent", NULL) == NULL && errno == EINVAL);
    errno = 0;
    assert(fc_join_path("parent", "") == NULL && errno == EINVAL);
}

/* Verify the existing regular-file-only scanner contract against actual
 * Linux inode types. No device nodes, privileged operations or live data. */
static void test_special_file_boundary(void)
{
    char root[] = "/tmp/fc-scan-special-XXXXXX";
    assert(mkdtemp(root) != NULL);
    size_t before = count_open_fds();
    char regular[PATH_MAX], fifo[PATH_MAX];
    int n = snprintf(regular, sizeof(regular), "%s/regular.txt", root);
    assert(n > 0 && (size_t)n < sizeof(regular));
    n = snprintf(fifo, sizeof(fifo), "%s/pipe.txt", root);
    assert(n > 0 && (size_t)n < sizeof(fifo));
    write_file(regular);
    assert(mkfifo(fifo, 0600) == 0);

    struct sockaddr_un address = {0};
    address.sun_family = AF_UNIX;
    n = snprintf(address.sun_path, sizeof(address.sun_path), "%s/socket.txt", root);
    assert(n > 0 && (size_t)n < sizeof(address.sun_path));
    int socket_fd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
    assert(socket_fd >= 0);
    assert(bind(socket_fd, (const struct sockaddr *)&address, sizeof(address)) == 0);
    struct stat metadata;
    assert(lstat(fifo, &metadata) == 0 && S_ISFIFO(metadata.st_mode));
    assert(lstat(address.sun_path, &metadata) == 0 && S_ISSOCK(metadata.st_mode));
    size_t with_socket = count_open_fds();

    for (int i = 0; i < 2; ++i)
    {
        found_count = 0;
        assert(scan_directory(root, collect, NULL) == 0);
        assert(found_count == 1 && strcmp(found[0], regular) == 0);
        assert(count_open_fds() == with_socket);
        assert(lstat(fifo, &metadata) == 0 && S_ISFIFO(metadata.st_mode));
        assert(lstat(address.sun_path, &metadata) == 0 && S_ISSOCK(metadata.st_mode));
        FILE *file = fopen(regular, "r");
        assert(file != NULL);
        char content[16];
        assert(fgets(content, sizeof(content), file) != NULL);
        assert(strcmp(content, "fixture\n") == 0);
        assert(fgetc(file) == EOF && !ferror(file));
        assert(fclose(file) == 0);
    }

    assert(close(socket_fd) == 0);
    assert(unlink(address.sun_path) == 0);
    assert(unlink(fifo) == 0);
    assert(unlink(regular) == 0);
    assert(rmdir(root) == 0);
    assert(count_open_fds() == before);
}

/* Exercise actual scanner size preflight, without allocating huge objects.
 * Derive the private frame extent from the initial allocation contract. */
static void test_frame_growth_size(void)
{
    size_t next = 0, bytes = 0;
    assert(fc_test_scanner_frame_growth_size(0, &next, &bytes) == 0);
    assert(next == 16U && bytes > 0 && bytes % next == 0);
    const size_t frame_size = bytes / next;
    assert(fc_test_scanner_frame_growth_size(next, &next, &bytes) == 0);
    assert(next == 32U && bytes == next * frame_size);

    const size_t limit = SIZE_MAX / frame_size / 2U;
    assert(limit > 32U);
    assert(fc_test_scanner_frame_growth_size(limit, &next, &bytes) == 0);
    assert(next == limit * 2U && bytes == next * frame_size);

    const size_t invalid[] = {limit + 1U, SIZE_MAX / 2U + 1U, SIZE_MAX};
    for (size_t i = 0; i < sizeof(invalid) / sizeof(invalid[0]); ++i)
    {
        next = 123U;
        bytes = 456U;
        errno = 0;
        assert(fc_test_scanner_frame_growth_size(invalid[i], &next, &bytes) == -1);
        assert(errno == EOVERFLOW && next == 123U && bytes == 456U);
    }
    assert(fc_test_scanner_frame_growth_size(32U, &next, &bytes) == 0);
    assert(next == 64U && bytes == next * frame_size);
}

/* Real single-chain fixture crosses 16, 32 and 64 active frames.
 * No sibling ordering assumptions: only the deepest directory has a file. */
static void test_multiple_frame_growth_failures(void)
{
    char root[] = "/tmp/fc-scan-growth-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char nested[PATH_MAX], deepest[PATH_MAX];
    int n = snprintf(nested, sizeof(nested), "%s", root);
    assert(n > 0 && (size_t)n < sizeof(nested));
    enum { CHILD_DEPTH = 65 };
    for (int depth = 0; depth < CHILD_DEPTH; ++depth)
    {
        size_t used = strlen(nested);
        assert(used + sizeof("/d") <= sizeof(nested));
        memcpy(nested + used, "/d", sizeof("/d"));
        assert(mkdir(nested, 0700) == 0);
    }
    n = snprintf(deepest, sizeof(deepest), "%s/keep.txt", nested);
    assert(n > 0 && (size_t)n < sizeof(deepest));
    write_file(deepest);

    const unsigned int expected_opens[] = {0, 16, 32, 64};
    size_t baseline = count_open_fds();
    for (size_t i = 0; i < sizeof(expected_opens) / sizeof(expected_opens[0]); ++i)
    {
        found_count = 0;
        fc_test_fail_scanner_child_open_after(0, 0);
        fc_test_fail_scanner_frame_growth_after((int)i);
        errno = 0;
        assert(scan_directory(root, collect, NULL) == -1);
        assert(errno == ENOMEM && found_count == 0);
        assert(fc_test_scanner_child_open_attempts() == expected_opens[i]);
        assert(count_open_fds() == baseline);
        char bytes[16] = {0};
        int fd = open(deepest, O_RDONLY | O_CLOEXEC);
        assert(fd >= 0 && read(fd, bytes, sizeof(bytes)) == 8);
        assert(memcmp(bytes, "fixture\n", 8) == 0 && close(fd) == 0);
        assert(count_open_fds() == baseline);

        /* Explicit disarm and fresh real traversal of the entire chain. */
        fc_test_fail_scanner_frame_growth_after(-1);
        fc_test_fail_scanner_child_open_after(0, 0);
        assert(scan_directory(root, collect, NULL) == 0);
        assert(found_count == 1 && strcmp(found[0], deepest) == 0);
        assert(fc_test_scanner_child_open_attempts() == CHILD_DEPTH);
        assert(count_open_fds() == baseline);
    }
    assert(unlink(deepest) == 0);
    for (int depth = 0; depth < CHILD_DEPTH; ++depth)
    {
        assert(rmdir(nested) == 0);
        char *separator = strrchr(nested, '/');
        assert(separator != NULL && strcmp(separator, "/d") == 0);
        *separator = '\0';
    }
    assert(strcmp(nested, root) == 0 && rmdir(root) == 0);
    assert(count_open_fds() == baseline);
}

/* A single real child directory; the root has no regular files. */
static void test_opened_identity_retry(void)
{
    char root[] = "/tmp/fc-scan-identity-retry-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char child[PATH_MAX], path[PATH_MAX];
    int n = snprintf(child, sizeof(child), "%s/child", root);
    assert(n > 0 && (size_t)n < sizeof(child));
    assert(mkdir(child, 0700) == 0);
    n = snprintf(path, sizeof(path), "%s/keep.txt", child);
    assert(n > 0 && (size_t)n < sizeof(path));
    write_file(path);
    const size_t baseline = count_open_fds();

    for (unsigned int interruptions = 0; interruptions <= 3; ++interruptions)
    {
        found_count = 0;
        fc_test_fail_scanner_child_open_after(0, 0);
        fc_test_fail_scanner_opened_stat_times(0, interruptions, EINTR);
        errno = 0;
        int result = scan_directory(root, collect, NULL);
        if (interruptions < 3)
        {
            assert(result == 0 && found_count == 1);
            assert(strcmp(found[0], path) == 0);
            assert(fc_test_scanner_opened_stat_attempts() == interruptions + 1);
        }
        else
        {
            assert(result == -1 && errno == EINTR && found_count == 0);
            assert(fc_test_scanner_opened_stat_attempts() == 3);
        }
        assert(fc_test_scanner_child_open_attempts() == 1);
        assert(count_open_fds() == baseline);
        int fd = open(path, O_RDONLY | O_CLOEXEC);
        char bytes[16] = {0};
        assert(fd >= 0 && read(fd, bytes, sizeof(bytes)) == 8);
        assert(memcmp(bytes, "fixture\n", 8) == 0 && close(fd) == 0);
    }

    found_count = 0;
    fc_test_fail_scanner_opened_stat_times(0, 1, ENOMEM);
    errno = 0;
    assert(scan_directory(root, collect, NULL) == -1);
    assert(errno == ENOMEM && found_count == 0);
    assert(fc_test_scanner_opened_stat_attempts() == 1);
    assert(count_open_fds() == baseline);
    fc_test_fail_scanner_opened_stat_times(0, 0, 0);
    found_count = 0;
    assert(scan_directory(root, collect, NULL) == 0);
    assert(found_count == 1 && strcmp(found[0], path) == 0);
    assert(fc_test_scanner_opened_stat_attempts() == 1);
    assert(count_open_fds() == baseline);
    assert(unlink(path) == 0 && rmdir(child) == 0 && rmdir(root) == 0);
}

/* Real two-child chain, cancellation before descent into either directory.
 * Inject the stop on each retry, including the final allowed interruption. */
static void test_opened_identity_cancellation(void)
{
    char root[] = "/tmp/fc-scan-identity-cancel-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char child[PATH_MAX], nested[PATH_MAX], path[PATH_MAX];
    int n = snprintf(child, sizeof(child), "%s/child", root);
    assert(n > 0 && (size_t)n < sizeof(child));
    assert(mkdir(child, 0700) == 0);
    n = snprintf(nested, sizeof(nested), "%s/nested", child);
    assert(n > 0 && (size_t)n < sizeof(nested));
    assert(mkdir(nested, 0700) == 0);
    n = snprintf(path, sizeof(path), "%s/keep.txt", nested);
    assert(n > 0 && (size_t)n < sizeof(path));
    write_file(path);
    size_t baseline = count_open_fds();
    atomic_int stop;
    atomic_init(&stop, 0);

    for (int successful = 0; successful <= 1; ++successful)
    {
        for (unsigned int interrupted = 1; interrupted <= 3; ++interrupted)
        {
            found_count = 0;
            atomic_store(&stop, 0);
            fc_test_fail_scanner_child_open_after(0, 0);
            fc_test_cancel_scanner_opened_stat_after(successful, interrupted, &stop);
            errno = 0;
            assert(scan_directory(root, collect, &stop) == -1);
            assert(errno == ECANCELED && atomic_load(&stop) != 0);
            assert(found_count == 0);
            assert(fc_test_scanner_child_open_attempts() == (unsigned int)successful + 1);
            assert(fc_test_scanner_opened_stat_attempts() == (unsigned int)successful + interrupted);
            assert(count_open_fds() == baseline);
            int fd = open(path, O_RDONLY | O_CLOEXEC);
            char bytes[16] = {0};
            assert(fd >= 0 && read(fd, bytes, sizeof(bytes)) == 8);
            assert(memcmp(bytes, "fixture\n", 8) == 0 && close(fd) == 0);

            /* Disarm before signal lifetime ends; rescan same real tree. */
            fc_test_fail_scanner_opened_stat_times(0, 0, 0);
            fc_test_fail_scanner_child_open_after(0, 0);
            atomic_store(&stop, 0);
            assert(scan_directory(root, collect, &stop) == 0);
            assert(found_count == 1 && strcmp(found[0], path) == 0);
            assert(fc_test_scanner_child_open_attempts() == 2);
            assert(fc_test_scanner_opened_stat_attempts() == 2);
            assert(count_open_fds() == baseline);
        }
    }
    assert(unlink(path) == 0 && rmdir(nested) == 0 && rmdir(child) == 0);
    assert(rmdir(root) == 0 && count_open_fds() == baseline);
}

/* Root identity retry is independent of the child identity fixture.
 * Failures must close the owned root fd before acquiring any child. */
static void test_root_identity_retry(void)
{
    char root[] = "/tmp/fc-scan-root-retry-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char child[PATH_MAX], path[PATH_MAX];
    int n = snprintf(child, sizeof(child), "%s/child", root);
    assert(n > 0 && (size_t)n < sizeof(child));
    assert(mkdir(child, 0700) == 0);
    n = snprintf(path, sizeof(path), "%s/keep.txt", child);
    assert(n > 0 && (size_t)n < sizeof(path));
    write_file(path);
    size_t baseline = count_open_fds();

    for (unsigned int interruptions = 0; interruptions <= 3; ++interruptions)
    {
        found_count = 0;
        fc_test_fail_scanner_child_open_after(0, 0);
        fc_test_fail_scanner_opened_stat_times(0, 0, 0);
        fc_test_fail_scanner_root_stat_times(interruptions, EINTR);
        errno = 0;
        int result = scan_directory(root, collect, NULL);
        if (interruptions < 3)
        {
            assert(result == 0 && found_count == 1);
            assert(strcmp(found[0], path) == 0);
            assert(fc_test_scanner_root_stat_attempts() == interruptions + 1);
            assert(fc_test_scanner_child_open_attempts() == 1);
            assert(fc_test_scanner_opened_stat_attempts() == 1);
        }
        else
        {
            assert(result == -1 && errno == EINTR && found_count == 0);
            assert(fc_test_scanner_root_stat_attempts() == 3);
            assert(fc_test_scanner_child_open_attempts() == 0);
            assert(fc_test_scanner_opened_stat_attempts() == 0);
        }
        assert(count_open_fds() == baseline);
    }
    const int errors[] = {ENOMEM, EIO};
    for (size_t i = 0; i < sizeof(errors) / sizeof(errors[0]); ++i)
    {
        found_count = 0;
        fc_test_fail_scanner_child_open_after(0, 0);
        fc_test_fail_scanner_opened_stat_times(0, 0, 0);
        fc_test_fail_scanner_root_stat_times(1, errors[i]);
        errno = 0;
        assert(scan_directory(root, collect, NULL) == -1);
        assert(errno == errors[i] && found_count == 0);
        assert(fc_test_scanner_root_stat_attempts() == 1);
        assert(fc_test_scanner_child_open_attempts() == 0);
        assert(fc_test_scanner_opened_stat_attempts() == 0);
        assert(count_open_fds() == baseline);
    }

    atomic_int stop;
    atomic_init(&stop, 0);
    for (unsigned int interruptions = 1; interruptions <= 3; ++interruptions)
    {
        found_count = 0;
        atomic_store(&stop, 0);
        fc_test_fail_scanner_child_open_after(0, 0);
        fc_test_fail_scanner_opened_stat_times(0, 0, 0);
        fc_test_cancel_scanner_root_stat_after(interruptions, &stop);
        errno = 0;
        assert(scan_directory(root, collect, &stop) == -1);
        assert(errno == ECANCELED && atomic_load(&stop) != 0);
        assert(found_count == 0);
        assert(fc_test_scanner_root_stat_attempts() == interruptions);
        assert(fc_test_scanner_child_open_attempts() == 0);
        assert(fc_test_scanner_opened_stat_attempts() == 0);
        assert(count_open_fds() == baseline);
        int fd = open(path, O_RDONLY | O_CLOEXEC);
        char bytes[16] = {0};
        assert(fd >= 0 && read(fd, bytes, sizeof(bytes)) == 8);
        assert(memcmp(bytes, "fixture\n", 8) == 0 && close(fd) == 0);

        fc_test_fail_scanner_root_stat_times(0, 0);
        atomic_store(&stop, 0);
        assert(scan_directory(root, collect, &stop) == 0);
        assert(found_count == 1 && strcmp(found[0], path) == 0);
        assert(fc_test_scanner_root_stat_attempts() == 1);
        assert(fc_test_scanner_child_open_attempts() == 1);
        assert(fc_test_scanner_opened_stat_attempts() == 1);
        assert(count_open_fds() == baseline);
    }
    fc_test_fail_scanner_root_stat_times(0, 0);
    assert(unlink(path) == 0 && rmdir(child) == 0 && rmdir(root) == 0);
    assert(count_open_fds() == baseline);
}

/* Trigger cancellation only after the real directory stream reports EOF. */
static void test_eof_cancellation(void)
{
    char root[] = "/tmp/fc-scan-eof-XXXXXX";
    assert(mkdtemp(root) != NULL);
    size_t baseline = count_open_fds();
    atomic_int stop;
    atomic_init(&stop, 0);

    found_count = 0;
    fc_test_cancel_scanner_at_eof(1, &stop);
    errno = 0;
    assert(scan_directory(root, collect, &stop) == -1);
    assert(errno == ECANCELED && atomic_load(&stop) == 1);
    assert(found_count == 0 && count_open_fds() == baseline);
    atomic_store(&stop, 0);
    assert(scan_directory(root, collect, &stop) == 0);
    assert(found_count == 0 && count_open_fds() == baseline);

    char child[PATH_MAX], file[PATH_MAX];
    int n = snprintf(child, sizeof child, "%s/child", root);
    assert(n > 0 && (size_t)n < sizeof child);
    assert(mkdir(child, 0700) == 0);
    n = snprintf(file, sizeof file, "%s/fixture", child);
    assert(n > 0 && (size_t)n < sizeof file);
    write_file(file);
    struct stat before, after;
    assert(stat(file, &before) == 0);

    for (size_t depth = 1; depth <= 2; ++depth)
    {
        found_count = 0;
        atomic_store(&stop, 0);
        fc_test_cancel_scanner_at_eof(depth, &stop);
        errno = 0;
        assert(scan_directory(root, collect, &stop) == -1);
        assert(errno == ECANCELED && atomic_load(&stop) == 1);
        assert(found_count == 1 && strcmp(found[0], file) == 0);
        assert(count_open_fds() == baseline);
        atomic_store(&stop, 0);
        found_count = 0;
        assert(scan_directory(root, collect, &stop) == 0);
        assert(found_count == 1 && strcmp(found[0], file) == 0);
        assert(count_open_fds() == baseline);
    }

    /* A previous metadata failure must still win over EOF cancellation. */
    found_count = 0;
    atomic_store(&stop, 0);
    fc_test_fail_next_scanner_stat(EACCES);
    fc_test_cancel_scanner_at_eof(1, &stop);
    errno = 0;
    assert(scan_directory(root, collect, &stop) == -1);
    assert(errno == EACCES && atomic_load(&stop) == 1);
    assert(found_count == 0 && count_open_fds() == baseline);
    fc_test_cancel_scanner_at_eof(0, NULL);
    atomic_store(&stop, 0);
    assert(scan_directory(root, collect, &stop) == 0);
    assert(found_count == 1 && strcmp(found[0], file) == 0);
    assert(count_open_fds() == baseline);

    assert(stat(file, &after) == 0);
    assert(before.st_dev == after.st_dev && before.st_ino == after.st_ino);
    assert(before.st_mode == after.st_mode && before.st_size == after.st_size);
    FILE *fp = fopen(file, "r");
    assert(fp != NULL);
    char bytes[16];
    assert(fgets(bytes, sizeof bytes, fp) != NULL);
    assert(strcmp(bytes, "fixture\n") == 0 && fgetc(fp) == EOF);
    assert(!ferror(fp) && fclose(fp) == 0);
    assert(unlink(file) == 0 && rmdir(child) == 0 && rmdir(root) == 0);
    assert(count_open_fds() == baseline);
    puts("scanner_eof_cancel=PASS empty=1 root=1 nested=1 first_error=1 recovery=4 preserved=1");
}

/* A single child isolates the openat retry budget from enumeration order. */
static void test_child_open_retry(void)
{
    char root[] = "/tmp/fc-scan-open-retry-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char child[PATH_MAX], path[PATH_MAX];
    int n = snprintf(child, sizeof child, "%s/child", root);
    assert(n > 0 && (size_t)n < sizeof child);
    assert(mkdir(child, 0700) == 0);
    n = snprintf(path, sizeof path, "%s/keep.txt", child);
    assert(n > 0 && (size_t)n < sizeof path);
    write_file(path);
    const size_t baseline = count_open_fds();
    struct stat before, after;
    assert(stat(path, &before) == 0);
    atomic_int stop;
    atomic_init(&stop, 0);

    for (unsigned int interruptions = 0; interruptions <= 3; ++interruptions)
    {
        found_count = 0;
        fc_test_fail_scanner_child_open_times(0, interruptions, EINTR);
        fc_test_fail_scanner_opened_stat_times(0, 0, 0);
        errno = 0;
        int result = scan_directory(root, collect, NULL);
        if (interruptions < 3)
        {
            assert(result == 0 && found_count == 1);
            assert(strcmp(found[0], path) == 0);
            assert(fc_test_scanner_child_open_attempts() == interruptions + 1);
            assert(fc_test_scanner_opened_stat_attempts() == 1);
        }
        else
        {
            assert(result == -1 && errno == EINTR && found_count == 0);
            assert(fc_test_scanner_child_open_attempts() == 3);
            assert(fc_test_scanner_opened_stat_attempts() == 0);
        }
        assert(count_open_fds() == baseline);
    }

    for (unsigned int interruptions = 1; interruptions <= 3; ++interruptions)
    {
        found_count = 0;
        atomic_store(&stop, 0);
        fc_test_cancel_scanner_child_open_after(0, interruptions, &stop);
        fc_test_fail_scanner_opened_stat_times(0, 0, 0);
        errno = 0;
        assert(scan_directory(root, collect, &stop) == -1);
        assert(errno == ECANCELED && atomic_load(&stop) == 1);
        assert(found_count == 0);
        assert(fc_test_scanner_child_open_attempts() == interruptions);
        assert(fc_test_scanner_opened_stat_attempts() == 0);
        assert(count_open_fds() == baseline);

        atomic_store(&stop, 0);
        fc_test_fail_scanner_child_open_times(0, 0, 0);
        assert(scan_directory(root, collect, &stop) == 0);
        assert(found_count == 1 && strcmp(found[0], path) == 0);
        assert(fc_test_scanner_child_open_attempts() == 1);
        assert(fc_test_scanner_opened_stat_attempts() == 1);
        assert(count_open_fds() == baseline);
    }

    /* Do not retry non-EINTR errors, including the existing race skips. */
    const int errors[] = {EACCES, ENOENT, ELOOP, EMFILE};
    for (size_t i = 0; i < sizeof errors / sizeof errors[0]; ++i)
    {
        found_count = 0;
        fc_test_fail_scanner_child_open_times(0, 1, errors[i]);
        fc_test_fail_scanner_opened_stat_times(0, 0, 0);
        errno = 0;
        int result = scan_directory(root, collect, NULL);
        if (errors[i] == ENOENT || errors[i] == ELOOP)
            assert(result == 0);
        else
            assert(result == -1 && errno == errors[i]);
        assert(found_count == 0);
        assert(fc_test_scanner_child_open_attempts() == 1);
        assert(fc_test_scanner_opened_stat_attempts() == 0);
        assert(count_open_fds() == baseline);
    }

    fc_test_fail_scanner_child_open_times(0, 0, 0);
    assert(scan_directory(root, collect, NULL) == 0);
    assert(found_count == 1 && strcmp(found[0], path) == 0);
    assert(count_open_fds() == baseline);
    assert(stat(path, &after) == 0);
    assert(before.st_dev == after.st_dev && before.st_ino == after.st_ino);
    assert(before.st_mode == after.st_mode && before.st_size == after.st_size);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    char bytes[16] = {0};
    assert(fd >= 0 && read(fd, bytes, sizeof bytes) == 8);
    assert(memcmp(bytes, "fixture\n", 8) == 0 && close(fd) == 0);
    assert(unlink(path) == 0 && rmdir(child) == 0 && rmdir(root) == 0);
    assert(count_open_fds() == baseline);
    puts("scanner_child_open_retry=PASS interruptions=0,1,2,3 cancel=1,2,3 non_eintr=4 recovery=4");
}

/* Root acquisition has an independent fault budget and must not leak fds. */
static void test_root_open_retry(void)
{
    char root[] = "/tmp/fc-scan-root-open-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char path[PATH_MAX], link_path[PATH_MAX], missing[PATH_MAX];
    int n = snprintf(path, sizeof path, "%s/keep.txt", root);
    assert(n > 0 && (size_t)n < sizeof path);
    write_file(path);
    n = snprintf(link_path, sizeof link_path, "%s/link", root);
    assert(n > 0 && (size_t)n < sizeof link_path);
    assert(symlink(root, link_path) == 0);
    n = snprintf(missing, sizeof missing, "%s/missing", root);
    assert(n > 0 && (size_t)n < sizeof missing);
    const size_t baseline = count_open_fds();
    struct stat before, after;
    assert(stat(path, &before) == 0);
    atomic_int stop;
    atomic_init(&stop, 0);

    for (unsigned int interruptions = 0; interruptions <= 3; ++interruptions)
    {
        found_count = 0;
        fc_test_fail_scanner_root_open_times(interruptions, EINTR);
        fc_test_fail_scanner_root_stat_times(0, 0);
        errno = 0;
        int result = scan_directory(root, collect, NULL);
        if (interruptions < 3)
        {
            assert(result == 0 && found_count == 1);
            assert(strcmp(found[0], path) == 0);
            assert(fc_test_scanner_root_open_attempts() == interruptions + 1);
            assert(fc_test_scanner_root_stat_attempts() == 1);
        }
        else
        {
            assert(result == -1 && errno == EINTR && found_count == 0);
            assert(fc_test_scanner_root_open_attempts() == 3);
            assert(fc_test_scanner_root_stat_attempts() == 0);
        }
        assert(count_open_fds() == baseline);
    }

    for (unsigned int interruptions = 1; interruptions <= 3; ++interruptions)
    {
        found_count = 0;
        atomic_store(&stop, 0);
        fc_test_cancel_scanner_root_open_after(interruptions, &stop);
        fc_test_fail_scanner_root_stat_times(0, 0);
        errno = 0;
        assert(scan_directory(root, collect, &stop) == -1);
        assert(errno == ECANCELED && atomic_load(&stop) == 1);
        assert(found_count == 0);
        assert(fc_test_scanner_root_open_attempts() == interruptions);
        assert(fc_test_scanner_root_stat_attempts() == 0);
        assert(count_open_fds() == baseline);
        atomic_store(&stop, 0);
        fc_test_fail_scanner_root_open_times(0, 0);
        assert(scan_directory(root, collect, &stop) == 0);
        assert(found_count == 1 && strcmp(found[0], path) == 0);
        assert(fc_test_scanner_root_open_attempts() == 1);
        assert(fc_test_scanner_root_stat_attempts() == 1);
        assert(count_open_fds() == baseline);
    }

    found_count = 0;
    atomic_store(&stop, 1);
    fc_test_fail_scanner_root_open_times(0, 0);
    fc_test_fail_scanner_root_stat_times(0, 0);
    assert(scan_directory(root, collect, &stop) == -1 && errno == ECANCELED);
    assert(found_count == 0 && fc_test_scanner_root_open_attempts() == 0);
    assert(fc_test_scanner_root_stat_attempts() == 0);
    atomic_store(&stop, 0);

    const int errors[] = {EACCES, EMFILE, ENOMEM, ENFILE};
    for (size_t i = 0; i < sizeof errors / sizeof errors[0]; ++i)
    {
        fc_test_fail_scanner_root_open_times(1, errors[i]);
        errno = 0;
        assert(scan_directory(root, collect, NULL) == -1 && errno == errors[i]);
        assert(fc_test_scanner_root_open_attempts() == 1);
        assert(fc_test_scanner_root_stat_attempts() == 0 && found_count == 0);
        assert(count_open_fds() == baseline);
    }

    fc_test_fail_scanner_root_open_times(1, EINTR);
    assert(scan_directory(link_path, collect, NULL) == -1);
    assert(errno == ELOOP || errno == ENOTDIR);
    assert(fc_test_scanner_root_open_attempts() == 2 && found_count == 0);
    assert(fc_test_scanner_root_stat_attempts() == 0);
    assert(count_open_fds() == baseline);
    fc_test_fail_scanner_root_open_times(1, EINTR);
    assert(scan_directory(missing, collect, NULL) == -1 && errno == ENOENT);
    assert(fc_test_scanner_root_open_attempts() == 2 && found_count == 0);
    assert(fc_test_scanner_root_stat_attempts() == 0);
    assert(count_open_fds() == baseline);

    fc_test_fail_scanner_root_open_times(0, 0);
    assert(scan_directory(root, collect, NULL) == 0);
    assert(found_count == 1 && strcmp(found[0], path) == 0);
    assert(count_open_fds() == baseline);
    assert(stat(path, &after) == 0);
    assert(before.st_dev == after.st_dev && before.st_ino == after.st_ino);
    assert(before.st_mode == after.st_mode && before.st_size == after.st_size);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    char bytes[16] = {0};
    assert(fd >= 0 && read(fd, bytes, sizeof bytes) == 8);
    assert(memcmp(bytes, "fixture\n", 8) == 0 && close(fd) == 0);
    assert(unlink(link_path) == 0 && unlink(path) == 0 && rmdir(root) == 0);
    assert(count_open_fds() == baseline);
    puts("scanner_root_open_retry=PASS interruptions=0,1,2,3 cancel=1,2,3 pre_cancel=1 non_eintr=4 symlink=1 missing=1 recovery=4");
}

/* Real root/child streams, with failures injected before ownership transfer. */
static void test_stream_acquisition_retry(void)
{
    char root[] = "/tmp/fc-scan-stream-retry-XXXXXX";
    assert(mkdtemp(root) != NULL);
    char child[PATH_MAX], path[PATH_MAX];
    int n = snprintf(child, sizeof child, "%s/child", root);
    assert(n > 0 && (size_t)n < sizeof child);
    assert(mkdir(child, 0700) == 0);
    n = snprintf(path, sizeof path, "%s/keep.txt", child);
    assert(n > 0 && (size_t)n < sizeof path);
    write_file(path);
    const size_t baseline = count_open_fds();
    struct stat before, after;
    assert(stat(path, &before) == 0);
    atomic_int stop;
    atomic_init(&stop, 0);

    for (int successful = 0; successful <= 1; ++successful)
    {
        for (unsigned int interruptions = 0; interruptions <= 3; ++interruptions)
        {
            found_count = 0;
            fc_test_fail_scanner_stream_times(successful, interruptions, EINTR);
            fc_test_fail_scanner_root_open_times(0, 0);
            fc_test_fail_scanner_child_open_after(0, 0);
            errno = 0;
            int result = scan_directory(root, collect, NULL);
            if (interruptions < 3)
            {
                assert(result == 0 && found_count == 1);
                assert(strcmp(found[0], path) == 0);
                assert(fc_test_scanner_stream_attempts() == 2U + interruptions);
                assert(fc_test_scanner_child_open_attempts() == 1);
            }
            else
            {
                assert(result == -1 && errno == EINTR && found_count == 0);
                assert(fc_test_scanner_stream_attempts() == (unsigned int)successful + 3U);
                assert(fc_test_scanner_child_open_attempts() == (unsigned int)successful);
            }
            assert(fc_test_scanner_root_open_attempts() == 1);
            assert(count_open_fds() == baseline);
        }

        for (unsigned int interruptions = 1; interruptions <= 3; ++interruptions)
        {
            found_count = 0;
            atomic_store(&stop, 0);
            fc_test_cancel_scanner_stream_after(successful, interruptions, &stop);
            fc_test_fail_scanner_root_open_times(0, 0);
            fc_test_fail_scanner_child_open_after(0, 0);
            errno = 0;
            assert(scan_directory(root, collect, &stop) == -1);
            assert(errno == ECANCELED && atomic_load(&stop) == 1);
            assert(found_count == 0);
            assert(fc_test_scanner_stream_attempts() == (unsigned int)successful + interruptions);
            assert(fc_test_scanner_root_open_attempts() == 1);
            assert(fc_test_scanner_child_open_attempts() == (unsigned int)successful);
            assert(count_open_fds() == baseline);

            atomic_store(&stop, 0);
            fc_test_fail_scanner_stream_times(0, 0, 0);
            assert(scan_directory(root, collect, &stop) == 0);
            assert(found_count == 1 && strcmp(found[0], path) == 0);
            assert(fc_test_scanner_stream_attempts() == 2);
            assert(count_open_fds() == baseline);
        }

        const int errors[] = {EACCES, EMFILE, ENOMEM, ENFILE};
        for (size_t i = 0; i < sizeof errors / sizeof errors[0]; ++i)
        {
            found_count = 0;
            fc_test_fail_scanner_stream_times(successful, 1, errors[i]);
            errno = 0;
            assert(scan_directory(root, collect, NULL) == -1 && errno == errors[i]);
            assert(fc_test_scanner_stream_attempts() == (unsigned int)successful + 1U);
            assert(found_count == 0 && count_open_fds() == baseline);
        }

        fc_test_fail_scanner_stream_times(0, 0, 0);
        assert(scan_directory(root, collect, NULL) == 0);
        assert(found_count == 1 && strcmp(found[0], path) == 0);
        assert(fc_test_scanner_stream_attempts() == 2);
        assert(count_open_fds() == baseline);
    }
    assert(stat(path, &after) == 0);
    assert(before.st_dev == after.st_dev && before.st_ino == after.st_ino);
    assert(before.st_mode == after.st_mode && before.st_size == after.st_size);
    int fd = open(path, O_RDONLY | O_CLOEXEC);
    char bytes[16] = {0};
    assert(fd >= 0 && read(fd, bytes, sizeof bytes) == 8);
    assert(memcmp(bytes, "fixture\n", 8) == 0 && close(fd) == 0);
    assert(unlink(path) == 0 && rmdir(child) == 0 && rmdir(root) == 0);
    assert(count_open_fds() == baseline);
    puts("scanner_stream_retry=PASS depths=2 interruptions=0,1,2,3 cancel=1,2,3 non_eintr=8 recovery=8");
}

int main(void)
{
    test_stream_acquisition_retry();
    test_root_open_retry();
    test_child_open_retry();
    test_eof_cancellation();
    test_root_identity_retry();
    test_opened_identity_cancellation();
    test_opened_identity_retry();
    test_multiple_frame_growth_failures();
    test_frame_growth_size();
    test_root_path_copy();
    test_path_join();
    test_special_file_boundary();
    char root_template[] = "/tmp/fc-scan-root-XXXXXX";
    char outside_template[] = "/tmp/fc-scan-outside-XXXXXX";
    char *root = mkdtemp(root_template);
    char *outside = mkdtemp(outside_template);
    assert(root != NULL && outside != NULL);

    char path[PATH_MAX], outside_file[PATH_MAX], outside_dir[PATH_MAX];
    int n = snprintf(path, sizeof(path), "%s/inside.txt", root);
    assert(n > 0 && (size_t)n < sizeof(path));
    write_file(path);

    n = snprintf(outside_file, sizeof(outside_file), "%s/secret.txt", outside);
    assert(n > 0 && (size_t)n < sizeof(outside_file));
    write_file(outside_file);

    n = snprintf(outside_dir, sizeof(outside_dir), "%s/external", outside);
    assert(n > 0 && (size_t)n < sizeof(outside_dir));
    assert(mkdir(outside_dir, 0700) == 0);
    char external_child[PATH_MAX];
    n = snprintf(external_child, sizeof(external_child), "%s/hidden.txt", outside_dir);
    assert(n > 0 && (size_t)n < sizeof(external_child));
    write_file(external_child);

    char nested[PATH_MAX];
    n = snprintf(nested, sizeof(nested), "%s", root);
    assert(n > 0 && (size_t)n < sizeof(nested));
    char component[181];
    memset(component, 'd', sizeof(component) - 1);
    component[sizeof(component) - 1] = '\0';

    enum { DEPTH = 20 };
    for (int i = 0; i < DEPTH; i++) {
        size_t used = strlen(nested);
        n = snprintf(nested + used, sizeof(nested) - used, "/%s",
                     i < 7 ? component : "d");
        assert(n > 0 && (size_t)n < sizeof(nested) - used);
        assert(mkdir(nested, 0700) == 0);
    }

    char deep_file[PATH_MAX];
    n = snprintf(deep_file, sizeof(deep_file), "%s/deep.bin", nested);
    assert(n > 0 && (size_t)n < sizeof(deep_file));
    write_file(deep_file);

    /* A second real nested directory must still be traversed normally. */
    char sibling[PATH_MAX], sibling_file[PATH_MAX];
    n = snprintf(sibling, sizeof(sibling), "%s/second", root);
    assert(n > 0 && (size_t)n < sizeof(sibling));
    assert(mkdir(sibling, 0700) == 0);
    n = snprintf(sibling_file, sizeof(sibling_file), "%s/ok.txt", sibling);
    assert(n > 0 && (size_t)n < sizeof(sibling_file));
    write_file(sibling_file);

    char link_path[PATH_MAX];
    n = snprintf(link_path, sizeof(link_path), "%s/file-link", root);
    assert(n > 0 && (size_t)n < sizeof(link_path));
    assert(symlink(outside_file, link_path) == 0);

    n = snprintf(link_path, sizeof(link_path), "%s/dir-link", root);
    assert(n > 0 && (size_t)n < sizeof(link_path));
    assert(symlink(outside_dir, link_path) == 0);

    found_count = 0;
    assert(scan_directory(root, collect, NULL) == 0);
    assert(found_count == 3);
    assert(strlen(deep_file) > 1024);
    int saw_inside = 0, saw_deep = 0, saw_sibling = 0;
    for (size_t i = 0; i < found_count; ++i) {
        saw_inside += strcmp(found[i], path) == 0;
        saw_deep += strcmp(found[i], deep_file) == 0;
        saw_sibling += strcmp(found[i], sibling_file) == 0;
    }
    assert(saw_inside == 1 && saw_deep == 1 && saw_sibling == 1);

    char root_link[PATH_MAX];
    n = snprintf(root_link, sizeof(root_link), "%s/root-link", outside);
    assert(n > 0 && (size_t)n < sizeof(root_link));
    assert(symlink(root, root_link) == 0);
    found_count = 0;
    assert(scan_directory(root_link, collect, NULL) == -1);
    assert(found_count == 0);

    char suffixed_root[PATH_MAX];
    for (int separators = 1; separators <= 3; ++separators)
    {
        n = snprintf(suffixed_root, sizeof(suffixed_root), "%s%.*s",
                     root_link, separators, "///");
        assert(n > 0 && (size_t)n < sizeof(suffixed_root));
        found_count = 0;
        errno = 0;
        assert(scan_directory(suffixed_root, collect, NULL) == -1);
        assert(errno == ENOTDIR || errno == ELOOP);
        assert(found_count == 0);

        n = snprintf(suffixed_root, sizeof(suffixed_root), "%s%.*s",
                     root, separators, "///");
        assert(n > 0 && (size_t)n < sizeof(suffixed_root));
        assert(scan_directory(suffixed_root, collect, NULL) == 0);
        assert(found_count == 3);
        int inside = 0, deep = 0, second = 0;
        for (size_t i = 0; i < found_count; ++i)
        {
            inside += strcmp(found[i], path) == 0;
            deep += strcmp(found[i], deep_file) == 0;
            second += strcmp(found[i], sibling_file) == 0;
        }
        assert(inside == 1 && deep == 1 && second == 1);
    }

    found_count = 0;
    errno = 0;
    assert(scan_directory(root, fail_after_one, NULL) == -1);
    assert(errno == ECANCELED);
    assert(found_count == 1);

    /* A callback that fails without setting errno must report EIO, not success. */
    found_count = 0;
    errno = 0;
    assert(scan_directory(root, fail_without_errno, NULL) == -1);
    assert(errno == EIO);
    assert(found_count == 1);
    assert(access(path, F_OK) == 0);
    assert(access(deep_file, F_OK) == 0);

    /* Invalid inputs fail before any traversal or callback invocation. */
    found_count = 0;
    errno = 0;
    assert(scan_directory(NULL, collect, NULL) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(scan_directory("", collect, NULL) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(scan_directory(root, NULL, NULL) == -1);
    assert(errno == EINVAL);
    assert(found_count == 0);

    atomic_int stop_signal;
    atomic_init(&stop_signal, SIGTERM);
    found_count = 0;
    errno = 0;
    assert(scan_directory(root, collect, &stop_signal) == -1);
    assert(errno == ECANCELED);
    assert(found_count == 0);

    char missing[PATH_MAX];
    n = snprintf(missing, sizeof(missing), "%s/not-created", root);
    assert(n > 0 && (size_t)n < sizeof(missing));
    errno = 0;
    assert(scan_directory(missing, collect, &stop_signal) == -1);
    assert(errno == ECANCELED);
    assert(found_count == 0);
    /* Input validation still precedes cancellation. */
    errno = 0;
    assert(scan_directory(NULL, collect, &stop_signal) == -1 && errno == EINVAL);
    atomic_store(&stop_signal, 0);
    errno = 0;
    assert(scan_directory(missing, collect, &stop_signal) == -1 && errno == ENOENT);

    atomic_init(&callback_stop, 0);
    found_count = 0;
    errno = 0;
    assert(scan_directory(root, cancel_after_one, &callback_stop) == -1);
    assert(errno == ECANCELED);
    assert(found_count == 1);
    assert(access(path, F_OK) == 0 && access(deep_file, F_OK) == 0);

    /* Two regular files ensure the second callback is reached independent of
     * directory enumeration order after the first metadata lookup fails. */
    char errors_dir[PATH_MAX], error_a[PATH_MAX], error_b[PATH_MAX];
    n = snprintf(errors_dir, sizeof(errors_dir), "%s/errors", root);
    assert(n > 0 && (size_t)n < sizeof(errors_dir));
    assert(mkdir(errors_dir, 0700) == 0);
    n = snprintf(error_a, sizeof(error_a), "%s/a.txt", errors_dir);
    assert(n > 0 && (size_t)n < sizeof(error_a));
    n = snprintf(error_b, sizeof(error_b), "%s/b.txt", errors_dir);
    assert(n > 0 && (size_t)n < sizeof(error_b));
    write_file(error_a);
    write_file(error_b);

    found_count = 0;
    fc_test_fail_next_scanner_stat(EACCES);
    errno = 0;
    assert(scan_directory(errors_dir, fail_with_permission_error, NULL) == -1);
    assert(errno == EACCES && found_count == 1);

    found_count = 0;
    atomic_store(&callback_stop, 0);
    fc_test_fail_next_scanner_stat(EACCES);
    errno = 0;
    assert(scan_directory(errors_dir, cancel_after_one, &callback_stop) == -1);
    assert(errno == EACCES && found_count == 1);
    assert(atomic_load(&callback_stop) == SIGTERM);

    found_count = 0;
    fc_test_fail_next_scanner_stat(EACCES);
    errno = 0;
    assert(scan_directory(errors_dir, collect, NULL) == -1);
    assert(errno == EACCES && found_count == 1);
    assert(access(error_a, F_OK) == 0 && access(error_b, F_OK) == 0);

    /* Retry a transient interruption without losing or duplicating either
     * file; a persistent interruption must exhaust exactly three attempts
     * for the first entry and retain EINTR while visiting the other. */
    size_t retry_fds = count_open_fds();
    for (unsigned int interruptions = 1; interruptions <= 2; ++interruptions)
    {
        found_count = 0;
        fc_test_fail_scanner_stat_times(interruptions, EINTR);
        assert(scan_directory(errors_dir, collect, NULL) == 0);
        assert(found_count == 2);
        assert(fc_test_scanner_stat_attempts() == interruptions + 2);
        assert((strcmp(found[0], error_a) == 0 && strcmp(found[1], error_b) == 0) ||
               (strcmp(found[0], error_b) == 0 && strcmp(found[1], error_a) == 0));
        assert(count_open_fds() == retry_fds);
    }
    found_count = 0;
    fc_test_fail_scanner_stat_times(3, EINTR);
    errno = 0;
    assert(scan_directory(errors_dir, collect, NULL) == -1);
    assert(errno == EINTR && found_count == 1);
    assert(fc_test_scanner_stat_attempts() == 4);
    assert(count_open_fds() == retry_fds);
    assert(access(error_a, F_OK) == 0 && access(error_b, F_OK) == 0);

    /* Deterministic cancellation between attempts and on the last allowed
     * interruption: no callback or further metadata lookup after stop. */
    for (unsigned int attempts = 1; attempts <= 3; ++attempts)
    {
        atomic_store(&stop_signal, 0);
        found_count = 0;
        fc_test_cancel_scanner_stat_after(attempts, &stop_signal);
        errno = 0;
        assert(scan_directory(errors_dir, collect, &stop_signal) == -1);
        assert(errno == ECANCELED && found_count == 0);
        assert(atomic_load(&stop_signal) != 0);
        assert(fc_test_scanner_stat_attempts() == attempts);
        assert(count_open_fds() == retry_fds);
        assert(access(error_a, F_OK) == 0 && access(error_b, F_OK) == 0);
        /* Explicitly disarm the test hook before a fresh scan. */
        fc_test_fail_scanner_stat_times(0, 0);
        atomic_store(&stop_signal, 0);
        assert(scan_directory(errors_dir, collect, &stop_signal) == 0);
        assert(found_count == 2 && fc_test_scanner_stat_attempts() == 2);
        assert((strcmp(found[0], error_a) == 0 && strcmp(found[1], error_b) == 0) ||
               (strcmp(found[0], error_b) == 0 && strcmp(found[1], error_a) == 0));
        assert(count_open_fds() == retry_fds);
    }

    puts("scanner_entry_eintr_cancel=PASS attempts=1,2,3 exhausted_without_cancel=1 recovery=3");

    /* Resource exhaustion during entry metadata lookup stops discovery,
     * rather than visiting the remaining file. Ordinary EACCES above
     * still permits the other entry to be examined. */
    size_t metadata_fds = count_open_fds();
    const int metadata_errors[] = {ENOMEM, EMFILE, ENFILE};
    for (size_t i = 0; i < sizeof(metadata_errors) / sizeof(metadata_errors[0]); ++i)
    {
        found_count = 0;
        fc_test_fail_next_scanner_stat(metadata_errors[i]);
        errno = 0;
        assert(scan_directory(errors_dir, collect, NULL) == -1);
        assert(errno == metadata_errors[i] && found_count == 0);
        assert(count_open_fds() == metadata_fds);
        assert(access(error_a, F_OK) == 0 && access(error_b, F_OK) == 0);
    }
    found_count = 0;
    assert(scan_directory(errors_dir, collect, NULL) == 0);
    assert(found_count == 2 && count_open_fds() == metadata_fds);
    assert(unlink(error_a) == 0 && unlink(error_b) == 0);
    assert(rmdir(errors_dir) == 0);

    /* Initial allocation and later growth (depth > 16) must unwind all
     * descriptors; no subsequent callbacks after the injected growth error. */
    size_t descriptors = count_open_fds();
    found_count = 0;
    fc_test_fail_scanner_frame_growth_after(0);
    errno = 0;
    assert(scan_directory(root, collect, NULL) == -1);
    assert(errno == ENOMEM && found_count == 0);
    assert(count_open_fds() == descriptors);

    found_count = 0;
    fc_test_fail_scanner_frame_growth_after(1);
    errno = 0;
    assert(scan_directory(root, collect, NULL) == -1);
    assert(errno == ENOMEM);
    assert(found_count <= 2);
    for (size_t i = 0; i < found_count; ++i)
        assert(strcmp(found[i], deep_file) != 0);
    assert(count_open_fds() == descriptors);

    found_count = 0;
    assert(scan_directory(root, collect, NULL) == 0);
    assert(found_count == 3);
    assert(count_open_fds() == descriptors);
    assert(access(path, F_OK) == 0 && access(deep_file, F_OK) == 0);

    /* Fail the first child acquisition: at least two real child directories
     * exist, so continuing after the failure would attempt another open. */
    const int resource_errors[] = {EMFILE, ENFILE, ENOMEM};
    for (size_t i = 0; i < sizeof(resource_errors) / sizeof(resource_errors[0]); ++i)
    {
        found_count = 0;
        fc_test_fail_scanner_child_open_after(0, resource_errors[i]);
        errno = 0;
        assert(scan_directory(root, collect, NULL) == -1);
        assert(errno == resource_errors[i]);
        assert(fc_test_scanner_child_open_attempts() == 1);
        assert(count_open_fds() == descriptors);
    }

    /* Fail after several successful opens to exercise nested-frame unwind. */
    found_count = 0;
    fc_test_fail_scanner_child_open_after(3, EMFILE);
    errno = 0;
    assert(scan_directory(root, collect, NULL) == -1);
    assert(errno == EMFILE);
    assert(fc_test_scanner_child_open_attempts() == 4);
    assert(count_open_fds() == descriptors);

    found_count = 0;
    assert(scan_directory(root, collect, NULL) == 0);
    assert(found_count == 3);
    assert(count_open_fds() == descriptors);
    assert(access(path, F_OK) == 0 && access(deep_file, F_OK) == 0);

    /* Stream acquisition fails after open: the raw descriptor remains
     * caller-owned. Check root failure and a nested acquisition failure. */
    found_count = 0;
    fc_test_fail_scanner_stream_after(0, ENOMEM);
    errno = 0;
    assert(scan_directory(root, collect, NULL) == -1);
    assert(errno == ENOMEM && found_count == 0);
    assert(count_open_fds() == descriptors);

    found_count = 0;
    fc_test_fail_scanner_child_open_after(0, 0);
    fc_test_fail_scanner_stream_after(1, ENOMEM);
    errno = 0;
    assert(scan_directory(root, collect, NULL) == -1);
    assert(errno == ENOMEM);
    assert(fc_test_scanner_child_open_attempts() == 1);
    assert(count_open_fds() == descriptors);

    found_count = 0;
    fc_test_fail_scanner_stream_after(4, ENOMEM);
    errno = 0;
    assert(scan_directory(root, collect, NULL) == -1);
    assert(errno == ENOMEM);
    assert(count_open_fds() == descriptors);

    /* Identity lookup failure occurs after a successful child open, but
     * before fdopendir transfers ownership. Exercise immediate and nested
     * failure independently of directory enumeration order. */
    const int successful_stats[] = {0, 3};
    for (size_t i = 0; i < sizeof(resource_errors) / sizeof(resource_errors[0]); ++i)
    {
        for (size_t j = 0; j < sizeof(successful_stats) / sizeof(successful_stats[0]); ++j)
        {
            found_count = 0;
            fc_test_fail_scanner_child_open_after(0, 0);
            fc_test_fail_scanner_opened_stat_after(successful_stats[j], resource_errors[i]);
            errno = 0;
            assert(scan_directory(root, collect, NULL) == -1);
            assert(errno == resource_errors[i]);
            assert(fc_test_scanner_child_open_attempts() == (unsigned int)(successful_stats[j] + 1));
            assert(count_open_fds() == descriptors);
            for (size_t k = 0; k < found_count; ++k)
                assert(strcmp(found[k], deep_file) != 0);
            assert(access(path, F_OK) == 0 && access(deep_file, F_OK) == 0);
            assert(access(sibling_file, F_OK) == 0);
            found_count = 0;
            assert(scan_directory(root, collect, NULL) == 0);
            assert(found_count == 3 && count_open_fds() == descriptors);
        }
    }

    /* readdir resource exhaustion is terminal, including nested streams.
     * The first child stream failure must prevent later sibling opens. */
    const size_t read_depths[] = {1, 2, 4};
    for (size_t i = 0; i < sizeof(resource_errors) / sizeof(resource_errors[0]); ++i)
    {
        for (size_t j = 0; j < sizeof(read_depths) / sizeof(read_depths[0]); ++j)
        {
            found_count = 0;
            fc_test_fail_scanner_child_open_after(0, 0);
            fc_test_fail_scanner_read_at_depth(read_depths[j], resource_errors[i]);
            errno = 0;
            assert(scan_directory(root, collect, NULL) == -1);
            assert(errno == resource_errors[i]);
            if (read_depths[j] == 1)
                assert(found_count == 0 && fc_test_scanner_child_open_attempts() == 0);
            if (read_depths[j] == 2)
                assert(fc_test_scanner_child_open_attempts() == 1);
            for (size_t k = 0; k < found_count; ++k)
                assert(strcmp(found[k], deep_file) != 0);
            assert(count_open_fds() == descriptors);
            assert(access(path, F_OK) == 0 && access(deep_file, F_OK) == 0);
            assert(access(sibling_file, F_OK) == 0);
            found_count = 0;
            assert(scan_directory(root, collect, NULL) == 0);
            assert(found_count == 3 && count_open_fds() == descriptors);
        }
    }

    /* Inject only the ancestry decision, not a privileged mount. The first
     * child is refused after real identity validation and before fdopendir.
     * The scanner must stop, preserve fixtures and release all descriptors. */
    found_count = 0;
    fc_test_fail_scanner_child_open_after(0, 0);
    fc_test_alias_next_scanner_child_to_ancestor();
    errno = 0;
    assert(scan_directory(root, collect, NULL) == -1);
    assert(errno == ELOOP);
    assert(fc_test_scanner_child_open_attempts() == 1);
    assert(count_open_fds() == descriptors);
    assert(access(path, F_OK) == 0 && access(deep_file, F_OK) == 0);
    assert(access(sibling_file, F_OK) == 0);
    found_count = 0;
    assert(scan_directory(root, collect, NULL) == 0);
    assert(found_count == 3 && count_open_fds() == descriptors);

    /* Scan only the single-chain subtree: at frame depth 18 the array
     * has grown beyond its initial 16 entries. A non-root parent alias
     * must be rejected even if the root identity does not match. */
    char chain_root[PATH_MAX];
    n = snprintf(chain_root, sizeof(chain_root), "%s/%s", root, component);
    assert(n > 0 && (size_t)n < sizeof(chain_root));
    found_count = 0;
    fc_test_fail_scanner_child_open_after(0, 0);
    fc_test_alias_scanner_child_to_parent_at_depth(18);
    errno = 0;
    assert(scan_directory(chain_root, collect, NULL) == -1);
    assert(errno == ELOOP && found_count == 0);
    assert(fc_test_scanner_child_open_attempts() == 18);
    assert(count_open_fds() == descriptors);
    assert(access(deep_file, F_OK) == 0);
    fc_test_alias_scanner_child_to_parent_at_depth(0);
    found_count = 0;
    assert(scan_directory(chain_root, collect, NULL) == 0);
    assert(found_count == 1 && strcmp(found[0], deep_file) == 0);
    assert(count_open_fds() == descriptors);

    test_real_descriptor_limit(root);
    assert(count_open_fds() == descriptors);
    found_count = 0;
    assert(scan_directory(root, collect, NULL) == 0);
    assert(found_count == 3);
    assert(count_open_fds() == descriptors);

    /* Remove only the known disposable fixtures on successful completion. */
    assert(unlink(root_link) == 0);
    assert(unlink(link_path) == 0); /* dir-link */
    n = snprintf(link_path, sizeof(link_path), "%s/file-link", root);
    assert(n > 0 && (size_t)n < sizeof(link_path));
    assert(unlink(link_path) == 0);
    assert(unlink(path) == 0);
    assert(unlink(deep_file) == 0);
    for (int i = 0; i < DEPTH; ++i)
    {
        assert(rmdir(nested) == 0);
        char *slash = strrchr(nested, '/');
        assert(slash != NULL);
        *slash = '\0';
    }
    assert(strcmp(nested, root) == 0);
    assert(unlink(sibling_file) == 0);
    assert(rmdir(sibling) == 0);
    assert(rmdir(root) == 0);
    assert(unlink(external_child) == 0);
    assert(rmdir(outside_dir) == 0);
    assert(unlink(outside_file) == 0);
    assert(rmdir(outside) == 0);

    puts("scanner symlink, long-path, and cancellation tests passed");
    return 0;
}
