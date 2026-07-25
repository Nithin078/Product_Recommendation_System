#include "heap.h"

MaxHeap *heap_create(int capacity) {
    if (capacity <= 0) capacity = 16;
    MaxHeap *h = (MaxHeap *)malloc(sizeof(MaxHeap));
    if (!h) return NULL;
    h->items = (HeapItem *)malloc((size_t)capacity * sizeof(HeapItem));
    if (!h->items) {
        free(h);
        return NULL;
    }
    h->size = 0;
    h->capacity = capacity;
    return h;
}

void heap_destroy(MaxHeap *h) {
    if (!h) return;
    free(h->items);
    free(h);
}

static void swap_items(HeapItem *a, HeapItem *b) {
    HeapItem t = *a;
    *a = *b;
    *b = t;
}

static void sift_up(MaxHeap *h, int idx) {
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (h->items[parent].score >= h->items[idx].score) break;
        swap_items(&h->items[parent], &h->items[idx]);
        idx = parent;
    }
}

static void sift_down(MaxHeap *h, int idx) {
    for (;;) {
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;
        int largest = idx;
        if (left < h->size && h->items[left].score > h->items[largest].score)
            largest = left;
        if (right < h->size && h->items[right].score > h->items[largest].score)
            largest = right;
        if (largest == idx) break;
        swap_items(&h->items[idx], &h->items[largest]);
        idx = largest;
    }
}

Status heap_push(MaxHeap *h, int product_id, double score) {
    if (h->size >= h->capacity) {
        int new_cap = h->capacity * 2;
        HeapItem *grown = (HeapItem *)realloc(h->items, (size_t)new_cap * sizeof(HeapItem));
        if (!grown) return STATUS_ERR;
        h->items = grown;
        h->capacity = new_cap;
    }
    h->items[h->size].product_id = product_id;
    h->items[h->size].score = score;
    sift_up(h, h->size);
    h->size++;
    return STATUS_OK;
}

Status heap_pop(MaxHeap *h, HeapItem *out) {
    if (h->size == 0) return STATUS_NOT_FOUND;
    if (out) *out = h->items[0];
    h->size--;
    if (h->size > 0) {
        h->items[0] = h->items[h->size];
        sift_down(h, 0);
    }
    return STATUS_OK;
}

bool heap_is_empty(const MaxHeap *h) {
    return h->size == 0;
}

int heap_size(const MaxHeap *h) {
    return h->size;
}
