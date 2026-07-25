#include "store.h"

Store *store_create(void) {
    Store *store = (Store *)calloc(1, sizeof(Store));
    if (!store) return NULL;
    store->users = hash_create(HASH_BUCKETS, user_destroy);
    store->products = hash_create(HASH_BUCKETS, product_destroy);
    store->co_graph = graph_create();
    if (!store->users || !store->products || !store->co_graph) {
        store_destroy(store);
        return NULL;
    }
    store->next_user_id = 1;
    store->next_product_id = 1;
    return store;
}

void store_destroy(Store *store) {
    if (!store) return;
    if (store->users) hash_destroy(store->users);
    if (store->products) hash_destroy(store->products);
    if (store->co_graph) graph_destroy(store->co_graph);
    free(store);
}

int store_add_user(Store *store, int id, const char *name) {
    if (!store || !name || !name[0]) return STATUS_ERR;
    if (id == 0) {
        id = store->next_user_id++;
    } else {
        if (hash_contains(store->users, id)) return STATUS_DUPLICATE;
        if (id >= store->next_user_id) store->next_user_id = id + 1;
    }
    User *u = user_create(id, name);
    if (!u) return STATUS_ERR;
    if (hash_put(store->users, id, u) != STATUS_OK) {
        user_destroy(u);
        return STATUS_ERR;
    }
    return id;
}

int store_add_product(Store *store, int id, const char *name, const char *category,
                      double price, const char *tags) {
    if (!store || !name || !name[0]) return STATUS_ERR;
    if (id == 0) {
        id = store->next_product_id++;
    } else {
        if (hash_contains(store->products, id)) return STATUS_DUPLICATE;
        if (id >= store->next_product_id) store->next_product_id = id + 1;
    }
    Product *p = product_create(id, name, category, price, tags);
    if (!p) return STATUS_ERR;
    if (hash_put(store->products, id, p) != STATUS_OK) {
        product_destroy(p);
        return STATUS_ERR;
    }
    graph_add_node(store->co_graph, id);
    return id;
}

User *store_get_user(const Store *store, int user_id) {
    return (User *)hash_get(store->users, user_id);
}

Product *store_get_product(const Store *store, int product_id) {
    return (Product *)hash_get(store->products, product_id);
}

/* Bump co-occurrence edges between product_id and each ID in history (excluding self). */
static void bump_with_history(Store *store, int product_id, const IntList *history, double weight) {
    for (ListNode *cur = history->head; cur; cur = cur->next) {
        if (cur->value != product_id) {
            graph_add_edge_weight(store->co_graph, product_id, cur->value, weight);
        }
    }
}

Status store_record_search(Store *store, int user_id, int product_id) {
    User *u = store_get_user(store, user_id);
    Product *p = store_get_product(store, product_id);
    if (!u || !p) return STATUS_NOT_FOUND;

    /* Co-occurrence with prior searches before inserting the new one */
    bump_with_history(store, product_id, &u->search_history, SEARCH_WEIGHT);

    list_push_front(&u->search_history, product_id);
    list_cap(&u->search_history, MAX_HISTORY);
    return STATUS_OK;
}

Status store_record_buy(Store *store, int user_id, int product_id) {
    User *u = store_get_user(store, user_id);
    Product *p = store_get_product(store, product_id);
    if (!u || !p) return STATUS_NOT_FOUND;

    /* Co-buy edges with products already purchased */
    bump_with_history(store, product_id, &u->purchase_history, BUY_WEIGHT);

    Status st = list_add_unique(&u->purchase_history, product_id);
    if (st == STATUS_ERR) return STATUS_ERR;
    /* Also treat buy as a strong search signal for recency */
    list_push_front(&u->search_history, product_id);
    list_cap(&u->search_history, MAX_HISTORY);
    return STATUS_OK;
}

static bool print_user_visit(int key, void *value, void *userdata) {
    (void)key;
    (void)userdata;
    user_print((const User *)value);
    return true;
}

void store_list_users(const Store *store) {
    printf("\n--- Users (%d) ---\n", hash_size(store->users));
    if (hash_size(store->users) == 0) {
        printf("  (none)\n");
        return;
    }
    hash_foreach(store->users, print_user_visit, NULL);
}

static bool print_product_visit(int key, void *value, void *userdata) {
    (void)key;
    (void)userdata;
    product_print((const Product *)value);
    return true;
}

void store_list_products(const Store *store) {
    printf("\n--- Products (%d) ---\n", hash_size(store->products));
    if (hash_size(store->products) == 0) {
        printf("  (none)\n");
        return;
    }
    printf("  %-8s %-24s | %-12s | %-10s | %s\n",
           "ID", "Name", "Category", "Price", "Tags");
    hash_foreach(store->products, print_product_visit, NULL);
}

Status store_load_demo(Store *store) {
    /* Products across categories */
    struct {
        int id;
        const char *name;
        const char *category;
        double price;
        const char *tags;
    } products[] = {
        {1,  "Laptop",        "Electronics", 999.00, "computer portable work"},
        {2,  "Wireless Mouse", "Electronics",  29.99, "computer accessory"},
        {3,  "Keyboard",      "Electronics",  59.99, "computer accessory"},
        {4,  "Monitor",       "Electronics", 249.00, "computer display"},
        {5,  "USB-C Hub",     "Electronics",  39.99, "computer accessory"},
        {6,  "Novel: Horizon","Books",        14.99, "fiction adventure"},
        {7,  "DSA Handbook",  "Books",        44.99, "education programming"},
        {8,  "Sci-Fi Omnibus","Books",        19.99, "fiction scifi"},
        {9,  "Running Shoes", "Sports",       89.99, "fitness footwear"},
        {10, "Yoga Mat",      "Sports",       24.99, "fitness home"},
        {11, "Hoodie",        "Clothing",     49.99, "casual warm"},
        {12, "Jeans",         "Clothing",     59.99, "casual denim"},
    };

    for (size_t i = 0; i < sizeof(products) / sizeof(products[0]); i++) {
        int r = store_add_product(store, products[i].id, products[i].name,
                                  products[i].category, products[i].price,
                                  products[i].tags);
        if (r < 0 && r != STATUS_DUPLICATE) return STATUS_ERR;
    }

    struct {
        int id;
        const char *name;
    } users[] = {
        {1, "Alice"},
        {2, "Bob"},
        {3, "Carol"},
        {4, "Dave"},
        {5, "Eve"},
    };

    for (size_t i = 0; i < sizeof(users) / sizeof(users[0]); i++) {
        int r = store_add_user(store, users[i].id, users[i].name);
        if (r < 0 && r != STATUS_DUPLICATE) return STATUS_ERR;
    }

    /* Interaction story for non-empty recommendations */
    /* Alice: electronics starter */
    store_record_buy(store, 1, 1);  /* Laptop */
    store_record_buy(store, 1, 2);  /* Mouse */
    store_record_search(store, 1, 4); /* browsed Monitor */

    /* Bob: full desk setup */
    store_record_buy(store, 2, 1);  /* Laptop */
    store_record_buy(store, 2, 3);  /* Keyboard */
    store_record_buy(store, 2, 4);  /* Monitor */
    store_record_search(store, 2, 5); /* USB-C Hub */

    /* Carol: books + light electronics */
    store_record_buy(store, 3, 6);  /* Novel */
    store_record_buy(store, 3, 7);  /* DSA Handbook */
    store_record_search(store, 3, 8); /* Sci-Fi */
    store_record_buy(store, 3, 2);  /* Mouse */

    /* Dave: sports + clothing */
    store_record_buy(store, 4, 9);  /* Shoes */
    store_record_buy(store, 4, 10); /* Yoga Mat */
    store_record_search(store, 4, 11); /* Hoodie */

    /* Eve: clothing only so far */
    store_record_buy(store, 5, 11); /* Hoodie */
    store_record_search(store, 5, 12); /* Jeans */

    return STATUS_OK;
}
