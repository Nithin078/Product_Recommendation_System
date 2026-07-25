#include "hash_table.h"

static unsigned int hash_key(int key, int buckets) {
    unsigned int k = (unsigned int)key;
    k ^= k >> 16;
    k *= 0x45d9f3bU;
    k ^= k >> 16;
    return k % (unsigned int)buckets;
}

HashTable *hash_create(int bucket_count, HashValueFreeFn free_value) {
    if (bucket_count <= 0) bucket_count = HASH_BUCKETS;
    HashTable *table = (HashTable *)malloc(sizeof(HashTable));
    if (!table) return NULL;
    table->buckets = (HashEntry **)calloc((size_t)bucket_count, sizeof(HashEntry *));
    if (!table->buckets) {
        free(table);
        return NULL;
    }
    table->bucket_count = bucket_count;
    table->size = 0;
    table->free_value = free_value;
    return table;
}

void hash_destroy(HashTable *table) {
    if (!table) return;
    for (int i = 0; i < table->bucket_count; i++) {
        HashEntry *cur = table->buckets[i];
        while (cur) {
            HashEntry *next = cur->next;
            if (table->free_value && cur->value) table->free_value(cur->value);
            free(cur);
            cur = next;
        }
    }
    free(table->buckets);
    free(table);
}

Status hash_put(HashTable *table, int key, void *value) {
    unsigned int idx = hash_key(key, table->bucket_count);
    HashEntry *cur = table->buckets[idx];
    while (cur) {
        if (cur->key == key) {
            if (table->free_value && cur->value && cur->value != value)
                table->free_value(cur->value);
            cur->value = value;
            return STATUS_OK;
        }
        cur = cur->next;
    }
    HashEntry *entry = (HashEntry *)malloc(sizeof(HashEntry));
    if (!entry) return STATUS_ERR;
    entry->key = key;
    entry->value = value;
    entry->next = table->buckets[idx];
    table->buckets[idx] = entry;
    table->size++;
    return STATUS_OK;
}

void *hash_get(const HashTable *table, int key) {
    unsigned int idx = hash_key(key, table->bucket_count);
    for (HashEntry *cur = table->buckets[idx]; cur; cur = cur->next) {
        if (cur->key == key) return cur->value;
    }
    return NULL;
}

bool hash_contains(const HashTable *table, int key) {
    return hash_get(table, key) != NULL;
}

int hash_size(const HashTable *table) {
    return table->size;
}

Status hash_remove(HashTable *table, int key) {
    unsigned int idx = hash_key(key, table->bucket_count);
    HashEntry *prev = NULL;
    HashEntry *cur = table->buckets[idx];
    while (cur) {
        if (cur->key == key) {
            if (prev) prev->next = cur->next;
            else table->buckets[idx] = cur->next;
            if (table->free_value && cur->value) table->free_value(cur->value);
            free(cur);
            table->size--;
            return STATUS_OK;
        }
        prev = cur;
        cur = cur->next;
    }
    return STATUS_NOT_FOUND;
}

void hash_foreach(const HashTable *table, HashVisitFn fn, void *userdata) {
    for (int i = 0; i < table->bucket_count; i++) {
        for (HashEntry *cur = table->buckets[i]; cur; cur = cur->next) {
            if (!fn(cur->key, cur->value, userdata)) return;
        }
    }
}
