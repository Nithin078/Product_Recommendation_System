#include "list.h"

void list_init(IntList *list) {
    list->head = NULL;
    list->size = 0;
}

void list_destroy(IntList *list) {
    ListNode *cur = list->head;
    while (cur) {
        ListNode *next = cur->next;
        free(cur);
        cur = next;
    }
    list->head = NULL;
    list->size = 0;
}

Status list_push_front(IntList *list, int value) {
    ListNode *node = (ListNode *)malloc(sizeof(ListNode));
    if (!node) return STATUS_ERR;
    node->value = value;
    node->next = list->head;
    list->head = node;
    list->size++;
    return STATUS_OK;
}

Status list_add_unique(IntList *list, int value) {
    if (list_contains(list, value)) return STATUS_DUPLICATE;
    return list_push_front(list, value);
}

bool list_contains(const IntList *list, int value) {
    for (ListNode *cur = list->head; cur; cur = cur->next) {
        if (cur->value == value) return true;
    }
    return false;
}

int list_length(const IntList *list) {
    return list->size;
}

bool list_remove(IntList *list, int value) {
    ListNode *prev = NULL;
    ListNode *cur = list->head;
    while (cur) {
        if (cur->value == value) {
            if (prev) prev->next = cur->next;
            else list->head = cur->next;
            free(cur);
            list->size--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

void list_cap(IntList *list, int max_len) {
    if (max_len < 0) max_len = 0;
    if (list->size <= max_len) return;

    /* Keep first max_len nodes; free the rest */
    ListNode *cur = list->head;
    for (int i = 1; cur && i < max_len; i++) {
        cur = cur->next;
    }
    if (!cur) return;

    ListNode *drop = cur->next;
    cur->next = NULL;
    while (drop) {
        ListNode *next = drop->next;
        free(drop);
        drop = next;
        list->size--;
    }
}

void list_foreach(const IntList *list, ListVisitFn fn, void *userdata) {
    for (ListNode *cur = list->head; cur; cur = cur->next) {
        if (!fn(cur->value, userdata)) break;
    }
}

int list_intersection_size(const IntList *a, const IntList *b) {
    int count = 0;
    for (ListNode *cur = a->head; cur; cur = cur->next) {
        if (list_contains(b, cur->value)) count++;
    }
    return count;
}

int list_union_size(const IntList *a, const IntList *b) {
    int inter = list_intersection_size(a, b);
    return a->size + b->size - inter;
}

double list_jaccard(const IntList *a, const IntList *b) {
    int uni = list_union_size(a, b);
    if (uni == 0) return 0.0;
    return (double)list_intersection_size(a, b) / (double)uni;
}
