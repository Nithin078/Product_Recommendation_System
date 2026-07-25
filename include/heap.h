#ifndef HEAP_H
#define HEAP_H

#include "common.h"

/* Binary max-heap of (product_id, score) pairs for top-K ranking. */

typedef struct {
    int product_id;
    double score;
} HeapItem;

typedef struct {
    HeapItem *items;
    int size;
    int capacity;
} MaxHeap;

MaxHeap *heap_create(int capacity);
void heap_destroy(MaxHeap *h);

Status heap_push(MaxHeap *h, int product_id, double score);

/* Pop maximum into *out. Returns STATUS_OK or STATUS_NOT_FOUND if empty. */
Status heap_pop(MaxHeap *h, HeapItem *out);

bool heap_is_empty(const MaxHeap *h);
int heap_size(const MaxHeap *h);

#endif /* HEAP_H */
