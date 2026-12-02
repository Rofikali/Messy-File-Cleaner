#define _GNU_SOURCE
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <sys/mman.h>
#include <unistd.h>

#include "utils/hashmap.h"
#include "utils/checked_size.h"
#include "utils/root_path.h"
#include <errno.h>

/* Direct arithmetic tests: no allocation or enormous object construction. */
static void test_checked_size_contract(void)
{
    const struct {
        size_t a, b;
        int valid;
        size_t product;
    } cases[] = {
        {0, 0, 1, 0}, {0, SIZE_MAX, 1, 0}, {SIZE_MAX, 0, 1, 0},
        {1, SIZE_MAX, 1, SIZE_MAX}, {SIZE_MAX, 1, 1, SIZE_MAX},
        {SIZE_MAX / 2, 2, 1, (SIZE_MAX / 2) * 2},
        {SIZE_MAX / 2 + 1, 2, 0, 0},
        {2, SIZE_MAX / 2 + 1, 0, 0},
        {SIZE_MAX, SIZE_MAX, 0, 0},
        {SIZE_MAX / sizeof(HashEntry), sizeof(HashEntry), 1,
         (SIZE_MAX / sizeof(HashEntry)) * sizeof(HashEntry)},
        {SIZE_MAX / sizeof(HashEntry) + 1, sizeof(HashEntry), 0, 0}
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        size_t result = 73;
        errno = EDOM;
        assert(fc_size_mul(cases[i].a, cases[i].b, &result) == cases[i].valid);
        assert(result == (cases[i].valid ? cases[i].product : 73));
        assert(errno == EDOM);
        assert(fc_size_mul(cases[i].a, cases[i].b, NULL) == cases[i].valid);
        assert(errno == EDOM);
    }
    size_t alias = SIZE_MAX;
    assert(!fc_size_mul(alias, 2, &alias) && alias == SIZE_MAX);
    alias = 17;
    assert(fc_size_mul(alias, 2, &alias) && alias == 34);
}

static void test_checked_add_and_path_layout(void)
{
    const struct {
        size_t a, b;
        int valid;
        size_t sum;
    } adds[] = {
        {0, 0, 1, 0}, {SIZE_MAX, 0, 1, SIZE_MAX},
        {0, SIZE_MAX, 1, SIZE_MAX}, {SIZE_MAX - 1, 1, 1, SIZE_MAX},
        {1, SIZE_MAX - 1, 1, SIZE_MAX}, {SIZE_MAX, 1, 0, 0},
        {1, SIZE_MAX, 0, 0}, {SIZE_MAX, SIZE_MAX, 0, 0},
        {SIZE_MAX / 2, SIZE_MAX / 2 + 1, 1, SIZE_MAX}
    };
    for (size_t i = 0; i < sizeof(adds) / sizeof(adds[0]); ++i)
    {
        size_t result = 73;
        errno = EDOM;
        assert(fc_size_add(adds[i].a, adds[i].b, &result) == adds[i].valid);
        assert(result == (adds[i].valid ? adds[i].sum : 73));
        assert(errno == EDOM);
        assert(fc_size_add(adds[i].a, adds[i].b, NULL) == adds[i].valid);
        assert(errno == EDOM);
    }
    size_t alias = SIZE_MAX;
    assert(!fc_size_add(alias, 1, &alias) && alias == SIZE_MAX);
    alias = 17;
    assert(fc_size_add(alias, 2, &alias) && alias == 19);

    const struct {
        size_t parent, name, separator;
        int valid;
        size_t offset, bytes;
    } layouts[] = {
        {1, 1, 0, 1, 1, 3}, {1, 1, 1, 1, 2, 4},
        {SIZE_MAX - 2, 1, 0, 1, SIZE_MAX - 2, SIZE_MAX},
        {SIZE_MAX - 3, 1, 1, 1, SIZE_MAX - 2, SIZE_MAX},
        {SIZE_MAX, 1, 1, 0, 0, 0},
        {SIZE_MAX - 1, 2, 0, 0, 0, 0},
        {SIZE_MAX - 1, 1, 0, 0, 0, 0},
        {1, 1, 2, 0, 0, 0}
    };
    for (size_t i = 0; i < sizeof(layouts) / sizeof(layouts[0]); ++i)
    {
        size_t offset = 17, bytes = 29;
        errno = EDOM;
        assert(fc_path_join_size(layouts[i].parent, layouts[i].name,
                                 layouts[i].separator, &offset, &bytes) ==
               layouts[i].valid);
        assert(offset == (layouts[i].valid ? layouts[i].offset : 17));
        assert(bytes == (layouts[i].valid ? layouts[i].bytes : 29));
        assert(errno == EDOM);
    }

    const char *parents[] = {"/", "root", "root/"};
    const char *expected[] = {"/child", "root/child", "root/child"};
    for (size_t i = 0; i < sizeof(parents) / sizeof(parents[0]); ++i)
    {
        char *joined = fc_join_path(parents[i], "child");
        assert(joined != NULL && strcmp(joined, expected[i]) == 0);
        free(joined);
    }
    char *root = fc_copy_root_path("///");
    assert(root != NULL && strcmp(root, "/") == 0);
    free(root);
    root = fc_copy_root_path("root///");
    assert(root != NULL && strcmp(root, "root") == 0);
    free(root);
    errno = 0;
    assert(fc_join_path("", "child") == NULL && errno == EINVAL);
    errno = 0;
    assert(fc_copy_root_path(NULL) == NULL && errno == EINVAL);
}

/* A valid map header does not establish validity of occupied slot contents. */
static void test_malformed_occupied_slot(void)
{
    HashMap map;
    HashEntry entry[1];
    hashmap_init(&map, entry, 1);
    assert(hashmap_put(&map, ".a", "A/") == 0);
    const HashEntry valid = entry[0];
    for (int scenario = 0; scenario < 4; ++scenario)
    {
        entry[0] = valid;
        switch (scenario)
        {
        case 0:
            memset(entry[0].key, 'k', sizeof(entry[0].key));
            break;
        case 1:
            memset(entry[0].value, 'v', sizeof(entry[0].value));
            break;
        case 2:
            entry[0].key[0] = '\0';
            break;
        default:
            entry[0].used = 2;
            break;
        }
        unsigned char snapshot[sizeof(entry)];
        memcpy(snapshot, entry, sizeof(snapshot));
        assert(hashmap_get(&map, ".a") == NULL);
        assert(hashmap_get(&map, ".missing") == NULL);
        assert(hashmap_put(&map, ".a", "Changed/") == -1);
        assert(hashmap_put(&map, ".missing", "Unexpected/") == -1);
        assert(map.size == 1 && map.capacity == 1);
        assert(memcmp(snapshot, entry, sizeof(snapshot)) == 0);
    }
    entry[0] = valid;
    assert(strcmp(hashmap_get(&map, ".a"), "A/") == 0);
    assert(hashmap_put(&map, ".a", "") == 0);
    assert(strcmp(hashmap_get(&map, ".a"), "") == 0);
}

/* DJB2 modulo four: ".b", ".f", ".j" all start in slot 1.
 * Use a second cluster starting at slot 3 to exercise wraparound. */
static void test_malformed_collision_chain(void)
{
    HashMap map;
    HashEntry entries[4] = {0};
    hashmap_init(&map, entries, 4);
    /* ".d" and ".h" hash to slot 3; ".h" wraps to slot 0.
     * ".b" hashes to slot 1 and is independently reachable. */
    assert(hashmap_put(&map, ".d", "D/") == 0);
    assert(hashmap_put(&map, ".h", "H/") == 0);
    assert(hashmap_put(&map, ".b", "B/") == 0);
    assert(strcmp(entries[3].key, ".d") == 0);
    assert(strcmp(entries[0].key, ".h") == 0);
    assert(strcmp(entries[1].key, ".b") == 0);
    assert(strcmp(hashmap_get(&map, ".h"), "H/") == 0);

    const HashEntry saved = entries[3];
    for (int scenario = 0; scenario < 4; ++scenario)
    {
        entries[3] = saved;
        switch (scenario)
        {
        case 0: memset(entries[3].key, 'k', sizeof(entries[3].key)); break;
        case 1: memset(entries[3].value, 'v', sizeof(entries[3].value)); break;
        case 2: entries[3].key[0] = '\0'; break;
        default: entries[3].used = -1; break;
        }
        unsigned char snapshot[sizeof(entries)];
        memcpy(snapshot, entries, sizeof(snapshot));
        assert(hashmap_get(&map, ".h") == NULL);
        assert(hashmap_get(&map, ".l") == NULL);
        assert(hashmap_put(&map, ".h", "Changed/") == -1);
        assert(hashmap_put(&map, ".l", "Unexpected/") == -1);
        assert(map.size == 3 && map.capacity == 4);
        assert(memcmp(snapshot, entries, sizeof(snapshot)) == 0);
        assert(strcmp(hashmap_get(&map, ".b"), "B/") == 0);
    }
    entries[3] = saved;
    assert(hashmap_put(&map, ".h", "Updated/") == 0);
    assert(strcmp(hashmap_get(&map, ".h"), "Updated/") == 0);
    assert(hashmap_put(&map, ".l", "L/") == 0);
    assert(map.size == 4);
    assert(strcmp(hashmap_get(&map, ".l"), "L/") == 0);
}

/* Exact-width nonterminated inputs exercise the bounded rejection path.
 * No fabricated invalid pointers or undersized nonterminated objects. */
static void test_hashmap_bounded_inputs(void)
{
    HashMap map;
    HashEntry entries[4] = {0};
    hashmap_init(&map, entries, 4);
    char key[MAX_KEY_LEN], value[MAX_VAL_LEN];
    memset(key, 'k', sizeof(key));
    memset(value, 'v', sizeof(value));
    assert(hashmap_put(&map, ".keep", "Keep/") == 0);
    unsigned char snapshot[sizeof(entries)];
    memcpy(snapshot, entries, sizeof(snapshot));
    assert(hashmap_get(&map, key) == NULL);
    assert(hashmap_put(&map, key, "X/") == -1);
    assert(hashmap_put(&map, ".new", value) == -1);
    assert(hashmap_put(&map, ".keep", value) == -1);
    assert(map.size == 1 && memcmp(snapshot, entries, sizeof(snapshot)) == 0);
    assert(strcmp(hashmap_get(&map, ".keep"), "Keep/") == 0);
    key[sizeof(key) - 1] = '\0';
    value[sizeof(value) - 1] = '\0';
    assert(hashmap_put(&map, key, value) == 0);
    assert(map.size == 2 && strcmp(hashmap_get(&map, key), value) == 0);
    puts("hashmap_bounded_inputs=PASS exact_width_rejected max_valid_accepted");
}

/* Linux guard pages turn an out-of-contract read into a test failure,
 * independent of whether the allocator or ASan would notice the read.
 * Both inputs end exactly at separate inaccessible page boundaries. */
static void test_hashmap_guard_page_inputs(void)
{
    long page_size = sysconf(_SC_PAGESIZE);
    assert(page_size > 0);
    size_t page = (size_t)page_size, length = 0;
    assert(page >= MAX_KEY_LEN && page >= MAX_VAL_LEN);
    assert(fc_size_mul(page, 4, &length));
    char *region = mmap(NULL, length, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(region != MAP_FAILED);
    assert(mprotect(region + page, page, PROT_NONE) == 0);
    assert(mprotect(region + 3 * page, page, PROT_NONE) == 0);
    char *key = region + page - MAX_KEY_LEN;
    char *value = region + 3 * page - MAX_VAL_LEN;
    memset(key, 'k', MAX_KEY_LEN);
    memset(value, 'v', MAX_VAL_LEN);
    assert(mprotect(region, page, PROT_READ) == 0);
    assert(mprotect(region + 2 * page, page, PROT_READ) == 0);

    HashMap map;
    HashEntry entries[8] = {0};
    hashmap_init(&map, entries, 8);
    assert(hashmap_put(&map, ".keep", "Keep/") == 0);
    unsigned char snapshot[sizeof(entries)];
    memcpy(snapshot, entries, sizeof(snapshot));
    assert(hashmap_get(&map, key) == NULL);
    assert(hashmap_put(&map, key, "X/") == -1);
    assert(hashmap_put(&map, ".new", value) == -1);
    assert(hashmap_put(&map, ".keep", value) == -1);
    assert(hashmap_put(&map, key, value) == -1);
    assert(map.size == 1 && memcmp(snapshot, entries, sizeof(snapshot)) == 0);
    assert(strcmp(hashmap_get(&map, ".keep"), "Keep/") == 0);

    /* Move the terminators into the final readable byte; maximal strings
     * must now work, including a borrowed lookup and an update. */
    assert(mprotect(region, page, PROT_READ | PROT_WRITE) == 0);
    assert(mprotect(region + 2 * page, page, PROT_READ | PROT_WRITE) == 0);
    key[MAX_KEY_LEN - 1] = '\0';
    value[MAX_VAL_LEN - 1] = '\0';
    assert(mprotect(region, page, PROT_READ) == 0);
    assert(mprotect(region + 2 * page, page, PROT_READ) == 0);
    assert(hashmap_put(&map, key, value) == 0);
    assert(strcmp(hashmap_get(&map, key), value) == 0);
    assert(hashmap_put(&map, key, value + 1) == 0);
    assert(map.size == 2 && strcmp(hashmap_get(&map, key), value + 1) == 0);

    /* A short string may provide fewer than the field width of readable
     * bytes. Its NUL, not the maximum width, must terminate scanning. */
    const char *short_key = key + MAX_KEY_LEN - 2;
    const char *empty_key = key + MAX_KEY_LEN - 1;
    const char *short_value = value + MAX_VAL_LEN - 2;
    const char *empty_value = value + MAX_VAL_LEN - 1;
    assert(hashmap_put(&map, short_key, short_value) == 0);
    assert(strcmp(hashmap_get(&map, short_key), "v") == 0);
    assert(hashmap_put(&map, short_key, empty_value) == 0);
    assert(strcmp(hashmap_get(&map, short_key), "") == 0);
    memcpy(snapshot, entries, sizeof(snapshot));
    assert(hashmap_get(&map, empty_key) == NULL);
    assert(hashmap_put(&map, empty_key, short_value) == -1);
    assert(map.size == 3 && memcmp(snapshot, entries, sizeof(snapshot)) == 0);

    /* No map result may retain a pointer into either caller input page. */
    assert(munmap(region, length) == 0);
    char expected_key[MAX_KEY_LEN], expected_value[MAX_VAL_LEN];
    memset(expected_key, 'k', sizeof(expected_key) - 1);
    expected_key[sizeof(expected_key) - 1] = '\0';
    memset(expected_value, 'v', sizeof(expected_value) - 2);
    expected_value[sizeof(expected_value) - 2] = '\0';
    assert(strcmp(hashmap_get(&map, expected_key), expected_value) == 0);
    assert(strcmp(hashmap_get(&map, "k"), "") == 0);
    assert(strcmp(hashmap_get(&map, ".keep"), "Keep/") == 0);
    puts("hashmap_guard_page_inputs=PASS rejection_max_short_empty_ownership");
}

/* Single-slot placement makes aliasing deterministic and tests simultaneous
 * source preservation, not just overlapping memcpy on one field. */
static void test_hashmap_insert_aliases(void)
{
    HashMap map;
    HashEntry entry[1] = {0};
    for (int scenario = 0; scenario < 4; ++scenario)
    {
        hashmap_init(&map, entry, 1);
        const char *key;
        const char *value;
        const char *expected_key = ".new";
        const char *expected_value = "Old/";
        switch (scenario)
        {
        case 0:
            strcpy(entry[0].key, "Old/");
            strcpy(entry[0].value, ".new");
            key = entry[0].value;
            value = entry[0].key;
            break;
        case 1:
            strcpy(entry[0].key, "x.new");
            strcpy(entry[0].value, "xOld/");
            key = entry[0].key + 1;
            value = entry[0].value + 1;
            break;
        case 2:
            strcpy(entry[0].key, "Old/");
            key = ".new";
            value = entry[0].key;
            break;
        default:
            strcpy(entry[0].value, ".new");
            key = entry[0].value;
            value = entry[0].value;
            expected_value = ".new";
            break;
        }
        assert(hashmap_put(&map, key, value) == 0);
        assert(map.size == 1 && entry[0].used == 1);
        assert(strcmp(entry[0].key, expected_key) == 0);
        assert(strcmp(hashmap_get(&map, expected_key), expected_value) == 0);
        assert(hashmap_put(&map, ".other", "Other/") == -1);
        assert(map.size == 1);
        assert(hashmap_put(&map, expected_key, "Updated/") == 0);
        assert(strcmp(hashmap_get(&map, expected_key), "Updated/") == 0);
    }
    puts("hashmap_insert_aliases=PASS cases=4");
}

static void test_hashmap_lookup_status(void)
{
    HashEntry entry[1] = {0};
    HashMap map;
    hashmap_init(&map, entry, 1);
    const char *result = "sentinel";
    assert(hashmap_lookup(&map, ".a", &result) == HASHMAP_LOOKUP_MISS);
    assert(result == NULL);
    assert(hashmap_put(&map, ".a", "") == 0);
    assert(hashmap_lookup(&map, ".a", &result) == HASHMAP_LOOKUP_FOUND);
    assert(result == entry[0].value && *result == '\0');
    assert(hashmap_lookup(&map, ".missing", &result) == HASHMAP_LOOKUP_MISS);
    assert(result == NULL);
    char key[MAX_KEY_LEN];
    memset(key, 'x', sizeof(key));
    result = "sentinel";
    assert(hashmap_lookup(&map, key, &result) == HASHMAP_LOOKUP_INVALID_KEY);
    assert(result == NULL);
    assert(hashmap_lookup(&map, NULL, &result) == HASHMAP_LOOKUP_INVALID_KEY);
    assert(result == NULL);
    assert(hashmap_lookup(&map, "", &result) == HASHMAP_LOOKUP_INVALID_KEY);
    assert(result == NULL);
    assert(hashmap_lookup(&map, ".a", NULL) == HASHMAP_LOOKUP_INVALID_OUTPUT);
    HashMap invalid = map;
    invalid.size = invalid.capacity + 1;
    assert(hashmap_lookup(&invalid, ".a", &result) == HASHMAP_LOOKUP_INVALID_MAP);
    assert(result == NULL);
    assert(hashmap_lookup(NULL, ".a", &result) == HASHMAP_LOOKUP_INVALID_MAP);
    assert(result == NULL);
    HashEntry saved = entry[0];
    memset(entry[0].value, 'x', sizeof(entry[0].value));
    unsigned char snapshot[sizeof(entry)];
    memcpy(snapshot, entry, sizeof(snapshot));
    assert(hashmap_lookup(&map, ".a", &result) == HASHMAP_LOOKUP_CORRUPT_ENTRY);
    assert(result == NULL && hashmap_get(&map, ".a") == NULL);
    assert(map.size == 1 && memcmp(snapshot, entry, sizeof(snapshot)) == 0);
    entry[0] = saved;
    assert(hashmap_put(&map, ".a", "Recovered/") == 0);
    assert(hashmap_lookup(&map, ".a", &result) == HASHMAP_LOOKUP_FOUND);
    assert(result == hashmap_get(&map, ".a") && strcmp(result, "Recovered/") == 0);
    puts("hashmap_lookup_status=PASS");
}

int main(void)
{
    HashMap map;
    HashEntry entries[8];

    hashmap_init(&map, entries, 8);
    assert(map.capacity == 8);
    assert(map.size == 0);
    assert(hashmap_get(&map, ".jpg") == NULL);

    assert(hashmap_put(&map, ".jpg", "Jpeg/") == 0);
    assert(map.size == 1);
    assert(strcmp(hashmap_get(&map, ".jpg"), "Jpeg/") == 0);

    assert(hashmap_put(&map, ".jpg", "Images/") == 0);
    assert(map.size == 1);
    assert(strcmp(hashmap_get(&map, ".jpg"), "Images/") == 0);

    /* Updating from a borrowed value must support overlapping source bytes. */
    const char *borrowed = hashmap_get(&map, ".jpg");
    assert(hashmap_put(&map, ".jpg", borrowed) == 0);
    assert(strcmp(hashmap_get(&map, ".jpg"), "Images/") == 0);
    borrowed = hashmap_get(&map, ".jpg");
    assert(hashmap_put(&map, ".jpg", borrowed + 1) == 0);
    assert(strcmp(hashmap_get(&map, ".jpg"), "mages/") == 0);
    assert(map.size == 1);
    assert(hashmap_put(&map, ".jpg", "Images/") == 0);

    assert(hashmap_put(&map, ".png", "Png/") == 0);
    assert(hashmap_put(&map, ".gif", "Gif/") == 0);
    assert(map.size == 3);
    assert(strcmp(hashmap_get(&map, ".png"), "Png/") == 0);
    assert(hashmap_get(&map, ".missing") == NULL);

    assert(hashmap_put(&map, "1234567890123456", "x") == -1);
    assert(hashmap_put(&map, ".bad", "1234567890123456789012345678901234567890123456789012345678901234") == -1);
    assert(map.size == 3);

    HashMap invalid;
    HashEntry invalid_entries[3];
    hashmap_init(&invalid, invalid_entries, 3);
    assert(invalid.capacity == 0);
    assert(hashmap_put(&invalid, ".txt", "Text/") == -1);
    assert(hashmap_get(&invalid, ".txt") == NULL);

    /* Malformed metadata must be rejected without probing or modifying entries. */
    HashMap malformed = map;
    malformed.size = map.capacity + 1;
    assert(hashmap_put(&malformed, ".jpg", "Changed/") == -1);
    assert(hashmap_get(&malformed, ".jpg") == NULL);
    assert(malformed.size == map.capacity + 1);
    assert(strcmp(hashmap_get(&map, ".jpg"), "Images/") == 0);
    assert(map.size == 3);

    /* A power-of-two capacity whose byte extent overflows size_t is invalid. */
    size_t impossible_capacity = SIZE_MAX / 2 + 1;
    malformed = map;
    malformed.capacity = impossible_capacity;
    assert(hashmap_put(&malformed, ".jpg", "Changed/") == -1);
    assert(hashmap_get(&malformed, ".jpg") == NULL);
    assert(strcmp(hashmap_get(&map, ".jpg"), "Images/") == 0);
    hashmap_init(&invalid, entries, impossible_capacity);
    assert(invalid.entries == NULL && invalid.capacity == 0 && invalid.size == 0);
    assert(strcmp(hashmap_get(&map, ".jpg"), "Images/") == 0);

    /* A contradictory full count with unused slots must not mutate storage. */
    malformed = map;
    malformed.size = malformed.capacity;
    unsigned char snapshot[sizeof(entries)];
    memcpy(snapshot, entries, sizeof(snapshot));
    assert(hashmap_put(&malformed, ".missing", "Unexpected/") == -1);
    assert(malformed.size == malformed.capacity);
    assert(memcmp(snapshot, entries, sizeof(snapshot)) == 0);
    assert(hashmap_get(&map, ".missing") == NULL);
    assert(map.size == 3);

    /* A genuinely full map still permits existing-key updates. */
    HashMap full;
    HashEntry full_entries[2];
    hashmap_init(&full, full_entries, 2);
    assert(hashmap_put(&full, ".a", "A/") == 0);
    assert(hashmap_put(&full, ".b", "B/") == 0);
    assert(full.size == full.capacity);
    assert(hashmap_put(&full, ".c", "C/") == -1);
    assert(hashmap_put(&full, ".a", "Updated/") == 0);
    assert(full.size == full.capacity);
    assert(strcmp(hashmap_get(&full, ".a"), "Updated/") == 0);
    assert(strcmp(hashmap_get(&full, ".b"), "B/") == 0);
    assert(hashmap_get(&full, ".c") == NULL);

    test_checked_size_contract();
    test_checked_add_and_path_layout();
    test_malformed_occupied_slot();
    test_malformed_collision_chain();
    test_hashmap_bounded_inputs();
    test_hashmap_guard_page_inputs();
    test_hashmap_insert_aliases();
    test_hashmap_lookup_status();
    puts("hashmap tests passed");
    return 0;
}
