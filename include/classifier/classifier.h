// ./include/classifier/classifier.h
// Classifier/classifier.h

#ifndef CLASSIFIER_H
#define CLASSIFIER_H

#include "utils/hashmap.h"

typedef struct
{
    HashMap *map;
    const char *default_folder;
} Classifier;

// 2. Declare the global variable SECOND
extern Classifier classifier;

// API: a NULL initialization context is a no-op.
void classifier_init(Classifier *c, HashMap *map, const char *def);
// Returns NULL for a NULL context or NULL/empty filename.
// Otherwise only the final component of a POSIX path is classified.
// A leading dot alone or a trailing dot is not an extension.
// filename must be a readable NUL-terminated byte string; no length limit.
// Missing/unusable map lookups (including rejected keys) return default_folder.
// A mapped empty value is returned as-is; a NULL fallback can yield NULL.
// The result borrows map storage or the caller-owned fallback, never filename.
// Caller keeps both owners alive and excludes concurrent map/context mutation.
// This is routing only: it does not validate a filesystem path or destination.
const char *classify(Classifier *c, const char *filename);

/* Internal opt-in routing status; legacy classify behavior is unchanged.
 * FOUND/FALLBACK have nonempty borrowed results. On other outcomes *out
 * is NULL. out must be writable and disjoint from inputs/map/context.
 * No-extension and overwidth extensions can use fallback; a map error
 * encountered during lookup cannot. This is not whole-map validation. */
typedef enum
{
    CLASSIFIER_ROUTE_FOUND,
    CLASSIFIER_ROUTE_FALLBACK,
    CLASSIFIER_ROUTE_INVALID_INPUT,
    CLASSIFIER_ROUTE_MAP_ERROR,
    CLASSIFIER_ROUTE_INVALID_DESTINATION
} ClassifierRouteStatus;
ClassifierRouteStatus classify_checked(Classifier *c, const char *filename,
                                       const char **out);

#endif
