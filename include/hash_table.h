#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include "common.h"

/* Integer-key hash table with separate chaining.
 * Values are opaque void* owned by the caller (or freed via destroy callback).
 */

typedef void (*HashValueFreeFn)(void *value);

typedef struct HashEntry {
    int key;
    void *value;
    struct HashEntry *next;
} HashEntry;

typedef struct {
    HashEntry **buckets;
    int bucket_count;
    int size;
    HashValueFreeFn free_value; /* optional; may be NULL */
} HashTable;

HashTable *hash_create(int bucket_count, HashValueFreeFn free_value);
void hash_destroy(HashTable *table);

/* Insert or replace. On replace, old value is freed if free_value is set. */
Status hash_put(HashTable *table, int key, void *value);

/* Returns value or NULL if missing */
void *hash_get(const HashTable *table, int key);

bool hash_contains(const HashTable *table, int key);
int hash_size(const HashTable *table);

/* Remove key; free value if free_value set. Returns STATUS_OK or STATUS_NOT_FOUND. */
Status hash_remove(HashTable *table, int key);

typedef bool (*HashVisitFn)(int key, void *value, void *userdata);
void hash_foreach(const HashTable *table, HashVisitFn fn, void *userdata);

#endif /* HASH_TABLE_H */
