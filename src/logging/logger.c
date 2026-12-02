#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include "logging/logger.h"

/* Display untrusted bytes as printable ASCII without altering the path.
 * Escape backslash as well, so escape-like literal names stay distinct.
 * Caller holds the stream lock for the entire record. */
static void print_path(FILE *stream, const char *path)
{
    static const char hex[] = "0123456789ABCDEF";
    for (const unsigned char *p = (const unsigned char *)path; *p; ++p)
    {
        if (*p >= 0x20 && *p <= 0x7e && *p != '\\')
            (void)fputc(*p, stream);
        else
        {
            (void)fputs("\\x", stream);
            (void)fputc(hex[*p >> 4], stream);
            (void)fputc(hex[*p & 0x0f], stream);
        }
    }
}

void fc_log_preview(FILE *stream, const char *source, const char *destination)
{
    int saved_errno = errno;
    flockfile(stream);
    (void)fputs("Would move: ", stream);
    print_path(stream, source);
    (void)fputs(" -> ", stream);
    print_path(stream, destination);
    (void)fputc('\n', stream);
    funlockfile(stream);
    errno = saved_errno;
}
