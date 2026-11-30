#ifndef FC_UTILS_CHECKED_SIZE_H
#define FC_UTILS_CHECKED_SIZE_H

#include <stddef.h>
#include <stdint.h>

/* Independently authored userspace arithmetic contract.
 * Return 1 if a*b is representable, otherwise 0.
 * An optional output receives the product only on success; NULL performs
 * validation alone. No allocation, errno mutation, or partial output. */
static inline int fc_size_mul(size_t a, size_t b, size_t *result)
{
    if (b != 0 && a > SIZE_MAX / b)
        return 0;
    if (result != NULL)
        *result = a * b;
    return 1;
}

/* Same transactional, errno-neutral contract for addition. */
static inline int fc_size_add(size_t a, size_t b, size_t *result)
{
    if (a > SIZE_MAX - b)
        return 0;
    if (result != NULL)
        *result = a + b;
    return 1;
}

#endif
