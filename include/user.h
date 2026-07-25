#ifndef USER_H
#define USER_H

#include "common.h"
#include "list.h"

typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    IntList search_history;   /* product IDs, most recent first */
    IntList purchase_history; /* distinct product IDs bought */
} User;

User *user_create(int id, const char *name);
void user_destroy(void *u); /* HashValueFreeFn compatible */
void user_print(const User *u);
void user_print_history(const User *u);

#endif /* USER_H */
