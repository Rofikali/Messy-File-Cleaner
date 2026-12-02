#include <string.h>
#include <stdint.h>

#include "utils/hashmap.h"
#include "utils/checked_size.h"

/* Unlike strlen, stop at the field limit even when no NUL is present.
 * Caller still provides readable bytes through NUL or the stated limit. */
static size_t bounded_length(const char *str, size_t limit)
{
    size_t length = 0;
    while (length < limit && str[length] != '\0')
        ++length;
    return length;
}

static unsigned long hash_str(const char *str)
{
    unsigned long hash = 5381UL;
    const unsigned char *cursor = (const unsigned char *)str;

    while (*cursor != '\0')
    {
        hash = ((hash << 5) + hash) + (unsigned long)*cursor;
        cursor++;
    }

    return hash;
}

static int valid_map(const HashMap *map)
{
    return map != NULL &&
           map->entries != NULL &&
           map->capacity != 0 &&
           (map->capacity & (map->capacity - 1)) == 0 &&
           fc_size_mul(map->capacity, sizeof(HashEntry), NULL) &&
           map->size <= map->capacity;
}

/* Only inspect an occupied slot within its declared fixed-size fields.
 * Caller still owns initialized storage and excludes concurrent mutation. */
static int valid_occupied_entry(const HashEntry *entry)
{
    return entry->used == 1 &&
           entry->key[0] != '\0' &&
           memchr(entry->key, '\0', sizeof(entry->key)) != NULL &&
           memchr(entry->value, '\0', sizeof(entry->value)) != NULL;
}

void hashmap_init(HashMap *map, HashEntry *buffer, size_t capacity)
{
    if (map == NULL)
        return;

    map->entries = NULL;
    map->capacity = 0;
    map->size = 0;

    if (buffer == NULL || capacity == 0 ||
        (capacity & (capacity - 1)) != 0 ||
        !fc_size_mul(capacity, sizeof(HashEntry), NULL))
        return;

    map->entries = buffer;
    map->capacity = capacity;

    for (size_t i = 0; i < capacity; i++)
    {
        map->entries[i].key[0] = '\0';
        map->entries[i].value[0] = '\0';
        map->entries[i].used = 0;
    }
}

int hashmap_put(HashMap *map, const char *key, const char *value)
{
    if (!valid_map(map) || key == NULL || value == NULL)
        return -1;

    size_t key_len = bounded_length(key, MAX_KEY_LEN);
    size_t value_len = bounded_length(value, MAX_VAL_LEN);
    if (key_len == 0 || key_len >= MAX_KEY_LEN || value_len >= MAX_VAL_LEN)
        return -1;

    size_t idx = (size_t)(hash_str(key) & (unsigned long)(map->capacity - 1));

    for (size_t i = 0; i < map->capacity; i++)
    {
        HashEntry *entry = &map->entries[idx];

        if (!entry->used)
        {
            /* A contradictory full-size count must not permit insertion. */
            if (map->size == map->capacity)
                return -1;
            /* Snapshot both sources before either destination changes.
             * Valid caller-owned strings may alias these unused fields. */
            char saved_key[MAX_KEY_LEN];
            char saved_value[MAX_VAL_LEN];
            memcpy(saved_key, key, key_len + 1);
            memcpy(saved_value, value, value_len + 1);
            memcpy(entry->key, saved_key, key_len + 1);
            memcpy(entry->value, saved_value, value_len + 1);
            entry->used = 1;
            map->size++;
            return 0;
        }

        if (!valid_occupied_entry(entry))
            return -1;

        if (strcmp(entry->key, key) == 0)
        {
            /* A caller may reuse the borrowed value or a suffix of it. */
            memmove(entry->value, value, value_len + 1);
            return 0;
        }

        idx = (idx + 1) & (map->capacity - 1);
    }

    return -1;
}

HashMapLookupStatus hashmap_lookup(HashMap *map, const char *key,
                                   const char **out)
{
    if (!out)
        return HASHMAP_LOOKUP_INVALID_OUTPUT;
    *out = NULL;
    if (!valid_map(map))
        return HASHMAP_LOOKUP_INVALID_MAP;
    if (key == NULL || key[0] == '\0' ||
        bounded_length(key, MAX_KEY_LEN) >= MAX_KEY_LEN)
        return HASHMAP_LOOKUP_INVALID_KEY;

    size_t idx = (size_t)(hash_str(key) & (unsigned long)(map->capacity - 1));
    for (size_t i = 0; i < map->capacity; i++)
    {
        HashEntry *entry = &map->entries[idx];
        if (!entry->used)
            return HASHMAP_LOOKUP_MISS;
        if (!valid_occupied_entry(entry))
            return HASHMAP_LOOKUP_CORRUPT_ENTRY;
        if (strcmp(entry->key, key) == 0)
        {
            *out = entry->value;
            return HASHMAP_LOOKUP_FOUND;
        }
        idx = (idx + 1) & (map->capacity - 1);
    }
    return HASHMAP_LOOKUP_MISS;
}

const char *hashmap_get(HashMap *map, const char *key)
{
    const char *value = NULL;
    (void)hashmap_lookup(map, key, &value);
    return value;
}
