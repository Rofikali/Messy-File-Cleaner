#ifndef FC_LOGGING_LOGGER_H
#define FC_LOGGING_LOGGER_H

#include <stdio.h>

/* Emit one escaped preview record under the caller-owned stream lock.
 * Source/destination must be readable NUL-terminated byte strings, remain
 * alive and unmodified during the call; stream must be valid and open.
 * No module-owned allocation, persistent storage, global configuration or
 * signal-handler use. May block on the stream; best-effort diagnostics,
 * not an audit log. Preserve caller errno and existing routing semantics. */
void fc_log_preview(FILE *stream, const char *source, const char *destination);

#endif
