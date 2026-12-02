// ./include/utils/hashmap.h
#ifndef HASHMAP_H
#define HASHMAP_H

#include <stddef.h>

#define MAX_KEY_LEN 16
#define MAX_VAL_LEN 64

typedef struct
{
    char key[MAX_KEY_LEN];   // ".jpg"
    char value[MAX_VAL_LEN]; // "Jpeg/"
    int used;
} HashEntry;

typedef struct
{
    HashEntry *entries;
    size_t capacity;
    size_t size;
} HashMap;

// API: caller owns initialized backing storage of at least capacity entries.
// Invalid capacity or size metadata is rejected; this cannot prove buffer extent.
void hashmap_init(HashMap *map, HashEntry *buffer, size_t capacity);
// Insertion cannot exceed declared capacity, even if an unused slot is found.
// Existing-key updates remain allowed at full capacity and accept borrowed values.
// Inputs must be readable through their NUL or MAX_KEY_LEN/MAX_VAL_LEN bytes;
// absent NUL within the respective limit is rejected (get checks key only).
// Insertions snapshot both strings before writes, including aliases into backing
// storage. Callers must still exclude concurrent mutation; no pointer validation.
// An encountered malformed occupied entry rejects the operation without mutation.
// This validates probed slots, not the entire map or caller pointer validity.
int hashmap_put(HashMap *map, const char *key, const char *value);
const char *hashmap_get(HashMap *map, const char *key);

/* Internal status-bearing lookup, same probing/ownership rules as get.
 * out must be caller-owned, writable and disjoint from the map and key;
 * cleared on non-hit. Only encountered slots are validated. */
typedef enum
{
    HASHMAP_LOOKUP_FOUND,
    HASHMAP_LOOKUP_MISS,
    HASHMAP_LOOKUP_INVALID_KEY,
    HASHMAP_LOOKUP_INVALID_MAP,
    HASHMAP_LOOKUP_CORRUPT_ENTRY,
    HASHMAP_LOOKUP_INVALID_OUTPUT
} HashMapLookupStatus;
HashMapLookupStatus hashmap_lookup(HashMap *map, const char *key,
                                   const char **out);

#endif
