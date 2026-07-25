#include "user.h"

User *user_create(int id, const char *name) {
    User *u = (User *)malloc(sizeof(User));
    if (!u) return NULL;
    u->id = id;
    str_copy(u->name, sizeof(u->name), name ? name : "");
    list_init(&u->search_history);
    list_init(&u->purchase_history);
    return u;
}

void user_destroy(void *ptr) {
    User *u = (User *)ptr;
    if (!u) return;
    list_destroy(&u->search_history);
    list_destroy(&u->purchase_history);
    free(u);
}

void user_print(const User *u) {
    if (!u) return;
    printf("  [ID %d] %-20s | searches: %d | purchases: %d\n",
           u->id, u->name,
           list_length(&u->search_history),
           list_length(&u->purchase_history));
}

static bool print_id(int value, void *userdata) {
    int *first = (int *)userdata;
    if (!*first) printf(", ");
    printf("%d", value);
    *first = 0;
    return true;
}

void user_print_history(const User *u) {
    if (!u) return;
    printf("User %d (%s)\n", u->id, u->name);

    printf("  Search history (recent first): ");
    if (list_length(&u->search_history) == 0) {
        printf("(empty)");
    } else {
        int first = 1;
        list_foreach(&u->search_history, print_id, &first);
    }
    printf("\n");

    printf("  Purchases: ");
    if (list_length(&u->purchase_history) == 0) {
        printf("(empty)");
    } else {
        int first = 1;
        list_foreach(&u->purchase_history, print_id, &first);
    }
    printf("\n");
}
