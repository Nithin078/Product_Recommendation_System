#ifndef LIST_H
#define LIST_H

#include "common.h"

/* Singly linked list of integers (product IDs, etc.) */

typedef struct ListNode {
    int value;
    struct ListNode *next;
} ListNode;

typedef struct {
    ListNode *head;
    int size;
} IntList;

void list_init(IntList *list);
void list_destroy(IntList *list);

/* Push to front (O(1)). Returns STATUS_OK or STATUS_ERR. */
Status list_push_front(IntList *list, int value);

/* Append if not already present (set-like). Returns STATUS_OK, STATUS_DUPLICATE, or STATUS_ERR. */
Status list_add_unique(IntList *list, int value);

bool list_contains(const IntList *list, int value);
int list_length(const IntList *list);

/* Remove first occurrence of value. Returns true if removed. */
bool list_remove(IntList *list, int value);

/* Cap list length from the end (drop oldest if pushed front). Keeps at most max_len nodes. */
void list_cap(IntList *list, int max_len);

/* Callback for foreach: return false to stop early */
typedef bool (*ListVisitFn)(int value, void *userdata);
void list_foreach(const IntList *list, ListVisitFn fn, void *userdata);

/* Intersection / union sizes for Jaccard (treats lists as sets of unique values) */
int list_intersection_size(const IntList *a, const IntList *b);
int list_union_size(const IntList *a, const IntList *b);

double list_jaccard(const IntList *a, const IntList *b);

#endif /* LIST_H */
