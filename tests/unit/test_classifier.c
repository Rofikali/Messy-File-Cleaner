#define _GNU_SOURCE
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include "utils/checked_size.h"

#include "classifier/classifier.h"

/* The legacy routing API intentionally uses the same fallback for a miss
 * and rejected map metadata/slot. Do not silently reinterpret that as an
 * error status; workers independently reject NULL/empty destinations. */
static void test_classifier_result_contract(void)
{
    HashEntry entry[1] = {0};
    HashMap map;
    Classifier c;
    char fallback[] = "Fallback/";
    hashmap_init(&map, entry, 1);
    assert(hashmap_put(&map, ".jpg", "Images/") == 0);
    classifier_init(&c, &map, fallback);
    const char *borrowed = hashmap_get(&map, ".jpg");
    assert(borrowed != NULL);
    assert(classify(&c, "a.jpg") == borrowed);
    assert(classify(&c, "a.unknown") == fallback);
    assert(classify(&c, "dir.jpg/") == fallback);
    assert(classify(&c, "dir.jpg/.jpg") == fallback);
    assert(classify(&c, "a.123456789012345") == fallback);
    assert(classify(&c, "") == NULL);

    assert(hashmap_put(&map, ".jpg", "") == 0);
    assert(classify(&c, "a.jpg") == borrowed && *borrowed == '\0');
    assert(hashmap_put(&map, ".jpg", "Updated/") == 0);
    assert(classify(&c, "a.jpg") == borrowed);
    assert(strcmp(borrowed, "Updated/") == 0);
    assert(map.size == 1);

    HashMap invalid = map;
    invalid.size = invalid.capacity + 1;
    classifier_init(&c, &invalid, fallback);
    assert(classify(&c, "a.jpg") == fallback);
    classifier_init(&c, NULL, fallback);
    assert(classify(&c, "a.jpg") == fallback);

    classifier_init(&c, &map, fallback);
    const HashEntry saved = entry[0];
    memset(entry[0].value, 'x', sizeof(entry[0].value));
    unsigned char snapshot[sizeof(entry)];
    memcpy(snapshot, entry, sizeof(snapshot));
    assert(classify(&c, "a.jpg") == fallback);
    assert(map.size == 1 && memcmp(snapshot, entry, sizeof(snapshot)) == 0);
    entry[0] = saved;
    assert(classify(&c, "a.jpg") == borrowed);

    classifier_init(&c, &map, NULL);
    assert(classify(&c, "a.jpg") == borrowed);
    assert(classify(&c, "missing") == NULL);
    assert(classify(&c, "a.missing") == NULL);
    classifier_init(&c, NULL, NULL);
    assert(classify(&c, "a.jpg") == NULL);
    puts("classifier_result_contract=PASS fallback_identity_empty_null_corruption");
}

/* A valid string may end at the final readable byte. Keep the source page
 * read-only during routing; the result cannot borrow any part of that page. */
static void test_classifier_protected_path(void)
{
    long page_size = sysconf(_SC_PAGESIZE);
    assert(page_size > 0);
    size_t page = (size_t)page_size, extent = 0;
    assert(page >= 32 && fc_size_mul(page, 2, &extent));
    char *region = mmap(NULL, extent, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(region != MAP_FAILED);
    assert(mprotect(region + page, page, PROT_NONE) == 0);
    HashEntry entries[4] = {0};
    HashMap map;
    Classifier c;
    char fallback[] = "Fallback/";
    hashmap_init(&map, entries, 4);
    assert(hashmap_put(&map, ".jpg", "Images/") == 0);
    assert(hashmap_put(&map, ".12345678901234", "Maximum/") == 0);
    classifier_init(&c, &map, fallback);
    const char *images = hashmap_get(&map, ".jpg");
    const char *maximum = hashmap_get(&map, ".12345678901234");
    assert(images != NULL && maximum != NULL);
    const struct {
        const char *path;
        const char *expected;
    } cases[] = {
        {"", NULL}, {"/", fallback}, {".jpg", fallback},
        {"a.jpg", images}, {"dir.jpg/plain", fallback},
        {"dir/.hidden.jpg", images}, {"dir/a.jpg/", fallback},
        {"a.", fallback}, {"a.12345678901234", maximum},
        {"a.123456789012345", fallback},
        {"dir//a.jpg", images}, {"a.JPG", fallback}
    };
    unsigned char snapshot[sizeof(entries)];
    memcpy(snapshot, entries, sizeof(snapshot));
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        const size_t bytes = strlen(cases[i].path) + 1;
        assert(bytes <= page);
        char *path = region + page - bytes;
        assert(mprotect(region, page, PROT_READ | PROT_WRITE) == 0);
        memcpy(path, cases[i].path, bytes);
        assert(mprotect(region, page, PROT_READ) == 0);
        assert(classify(&c, path) == cases[i].expected);
        const char *checked = "sentinel";
        ClassifierRouteStatus expected_status = cases[i].expected == NULL
            ? CLASSIFIER_ROUTE_INVALID_INPUT
            : cases[i].expected == fallback
                ? CLASSIFIER_ROUTE_FALLBACK : CLASSIFIER_ROUTE_FOUND;
        assert(classify_checked(&c, path, &checked) == expected_status);
        assert(checked == cases[i].expected);
        assert(memcmp(path, cases[i].path, bytes) == 0);
        assert(map.size == 2 && memcmp(snapshot, entries, sizeof(snapshot)) == 0);
    }
    /* Long valid paths remain supported; no arbitrary native event-size cap
     * is imposed on this separate string-routing contract. */
    assert(mprotect(region, page, PROT_READ | PROT_WRITE) == 0);
    memset(region, 'a', page);
    memcpy(region + page - sizeof("/a.jpg"), "/a.jpg", sizeof("/a.jpg"));
    assert(mprotect(region, page, PROT_READ) == 0);
    const char *result = classify(&c, region);
    assert(result == images);
    const char *checked = NULL;
    assert(classify_checked(&c, region, &checked) == CLASSIFIER_ROUTE_FOUND);
    assert(checked == images);
    assert(munmap(region, extent) == 0);
    assert(strcmp(checked, "Images/") == 0);
    assert(strcmp(result, "Images/") == 0);
    assert(strcmp(maximum, "Maximum/") == 0);
    assert(map.size == 2 && memcmp(snapshot, entries, sizeof(snapshot)) == 0);
    puts("classifier_protected_path=PASS cases=13 legacy_and_checked borrowed_result_identity");
}

static void test_classifier_checked_route(void)
{
    HashEntry entry[1] = {0};
    HashMap map;
    Classifier c;
    char fallback[] = "Fallback/";
    const char *result = "sentinel";
    hashmap_init(&map, entry, 1);
    assert(hashmap_put(&map, ".jpg", "Images/") == 0);
    classifier_init(&c, &map, fallback);
    assert(classify_checked(&c, "a.jpg", &result) == CLASSIFIER_ROUTE_FOUND);
    assert(result == classify(&c, "a.jpg"));
    assert(classify_checked(&c, "a.missing", &result) == CLASSIFIER_ROUTE_FALLBACK);
    assert(result == fallback);
    assert(classify_checked(&c, "a.123456789012345", &result) == CLASSIFIER_ROUTE_FALLBACK);
    assert(result == fallback);
    assert(classify_checked(&c, "dir.jpg/plain", &result) == CLASSIFIER_ROUTE_FALLBACK);
    assert(result == fallback);
    assert(classify_checked(&c, "", &result) == CLASSIFIER_ROUTE_INVALID_INPUT);
    assert(result == NULL);
    assert(classify_checked(&c, NULL, &result) == CLASSIFIER_ROUTE_INVALID_INPUT);
    assert(result == NULL);
    assert(classify_checked(NULL, "a.jpg", &result) == CLASSIFIER_ROUTE_INVALID_INPUT);
    assert(result == NULL);
    assert(classify_checked(&c, "a.jpg", NULL) == CLASSIFIER_ROUTE_INVALID_INPUT);
    assert(hashmap_put(&map, ".jpg", "") == 0);
    assert(classify_checked(&c, "a.jpg", &result) == CLASSIFIER_ROUTE_INVALID_DESTINATION);
    assert(result == NULL && *classify(&c, "a.jpg") == '\0');
    assert(hashmap_put(&map, ".jpg", "Images/") == 0);
    HashMap invalid = map;
    invalid.size = invalid.capacity + 1;
    classifier_init(&c, &invalid, fallback);
    assert(classify_checked(&c, "a.jpg", &result) == CLASSIFIER_ROUTE_MAP_ERROR);
    assert(result == NULL && classify(&c, "a.jpg") == fallback);
    classifier_init(&c, NULL, fallback);
    assert(classify_checked(&c, "a.jpg", &result) == CLASSIFIER_ROUTE_MAP_ERROR);
    assert(result == NULL);
    assert(classify_checked(&c, "plain", &result) == CLASSIFIER_ROUTE_FALLBACK);
    assert(result == fallback);
    classifier_init(&c, &map, fallback);
    HashEntry saved = entry[0];
    memset(entry[0].value, 'x', sizeof(entry[0].value));
    assert(classify_checked(&c, "a.jpg", &result) == CLASSIFIER_ROUTE_MAP_ERROR);
    assert(result == NULL && classify(&c, "a.jpg") == fallback);
    entry[0] = saved;
    assert(classify_checked(&c, "a.jpg", &result) == CLASSIFIER_ROUTE_FOUND);
    assert(result == classify(&c, "a.jpg"));
    classifier_init(&c, &map, NULL);
    assert(classify_checked(&c, "plain", &result) == CLASSIFIER_ROUTE_INVALID_DESTINATION);
    assert(result == NULL);
    classifier_init(&c, &map, "");
    assert(classify_checked(&c, "a.missing", &result) == CLASSIFIER_ROUTE_INVALID_DESTINATION);
    assert(result == NULL);
    puts("classifier_checked_route=PASS legacy_compatibility_preserved");
}

int main(void)
{
    HashEntry entries[16];
    HashMap map;
    Classifier c;
    hashmap_init(&map, entries, 16);
    assert(hashmap_put(&map, ".jpg", "Images/") == 0);
    assert(hashmap_put(&map, ".gz", "Archives/") == 0);
    assert(hashmap_put(&map, ".profile", "Profiles/") == 0);
    assert(hashmap_put(&map, ".x/plain", "Wrong/") == 0);
    assert(hashmap_put(&map, ".", "Wrong/") == 0);
    classifier_init(&c, &map, "Others/");

    classifier_init(NULL, &map, "Others/");
    assert(classify(NULL, "photo.jpg") == NULL);
    assert(classify(&c, NULL) == NULL);
    assert(classify(&c, "") == NULL);
    assert(classify(NULL, NULL) == NULL);
    assert(map.size == 5);

    assert(strcmp(classify(&c, "photo.jpg"), "Images/") == 0);
    assert(strcmp(classify(&c, "/tmp/dir.x/photo.jpg"), "Images/") == 0);
    assert(strcmp(classify(&c, "/tmp/dir.x/plain"), "Others/") == 0);
    assert(strcmp(classify(&c, "dir/.profile"), "Others/") == 0);
    assert(strcmp(classify(&c, ".profile"), "Others/") == 0);
    assert(strcmp(classify(&c, "dir/.archive.gz"), "Archives/") == 0);
    assert(strcmp(classify(&c, "archive.tar.gz"), "Archives/") == 0);
    assert(strcmp(classify(&c, "dir/name."), "Others/") == 0);
    assert(strcmp(classify(&c, "dir/"), "Others/") == 0);
    assert(strcmp(classify(&c, "photo.JPG"), "Others/") == 0);
    assert(map.size == 5);
    test_classifier_result_contract();
    test_classifier_protected_path();
    test_classifier_checked_route();
    puts("classifier tests passed");
    return 0;
}
