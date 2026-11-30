#ifndef FC_ROOT_PATH_H
#define FC_ROOT_PATH_H

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "utils/checked_size.h"

/* Internal Linux lexical helper: return an owned copy, trimming only trailing
 * slashes while preserving a single root slash. Caller frees the result.
 * No filesystem access, dot resolution, ancestor validation or canonicalization.
 * NULL/empty input returns NULL/EINVAL; allocation failure propagates errno. */
static inline char *fc_copy_root_path(const char *path)
{
    if (!path || path[0] == '\0')
    {
        errno = EINVAL;
        return NULL;
    }

    size_t length = strlen(path);
    while (length > 1 && path[length - 1] == '/')
        --length;

    size_t bytes;
    if (!fc_size_add(length, 1U, &bytes))
    {
        errno = EOVERFLOW;
        return NULL;
    }
    char *copy = malloc(bytes);
    if (!copy)
        return NULL;
    memcpy(copy, path, length);
    copy[length] = '\0';
    return copy;
}

/* Internal numeric layout; no dereference, allocation or errno mutation.
 * Both outputs are published only after every sum is representable.
 * Separator is either zero or one; outputs must be distinct and non-NULL. */
static inline int fc_path_join_size(size_t parent_len, size_t name_len,
                                    size_t separator, size_t *name_offset,
                                    size_t *bytes)
{
    size_t offset, extent;
    if (separator > 1U ||
        !fc_size_add(parent_len, separator, &offset) ||
        !fc_size_add(offset, name_len, &extent) ||
        !fc_size_add(extent, 1U, &extent))
        return 0;
    *name_offset = offset;
    *bytes = extent;
    return 1;
}

/* Join nonempty lexical strings, adding a separator only when needed.
 * Returns an owned copy or NULL/errno; caller validates component policy.
 * Does not resolve or validate filesystem entries. */
static inline char *fc_join_path(const char *parent, const char *name)
{
    if (!parent || !parent[0] || !name || !name[0])
    {
        errno = EINVAL;
        return NULL;
    }

    size_t parent_len = strlen(parent);
    size_t name_len = strlen(name);
    size_t separator = parent[parent_len - 1] != '/' ? 1U : 0U;
    size_t name_offset, bytes;
    if (!fc_path_join_size(parent_len, name_len, separator, &name_offset, &bytes))
    {
        errno = EOVERFLOW;
        return NULL;
    }

    char *joined = malloc(bytes);
    if (!joined)
        return NULL;
    memcpy(joined, parent, parent_len);
    if (separator)
        joined[parent_len] = '/';
    memcpy(joined + name_offset, name, bytes - name_offset);
    return joined;
}

#endif
