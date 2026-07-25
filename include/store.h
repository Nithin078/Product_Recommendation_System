#ifndef STORE_H
#define STORE_H

#include "common.h"
#include "hash_table.h"
#include "graph.h"
#include "user.h"
#include "product.h"

/* Central catalog: users, products, co-occurrence graph. */

typedef struct {
    HashTable *users;    /* id -> User* */
    HashTable *products; /* id -> Product* */
    Graph *co_graph;     /* product co-occurrence */
    int next_user_id;
    int next_product_id;
} Store;

Store *store_create(void);
void store_destroy(Store *store);

/* Add with explicit id, or use 0 to auto-assign. Returns new id or STATUS_* negative. */
int store_add_user(Store *store, int id, const char *name);
int store_add_product(Store *store, int id, const char *name, const char *category,
                      double price, const char *tags);

User *store_get_user(const Store *store, int user_id);
Product *store_get_product(const Store *store, int product_id);

Status store_record_search(Store *store, int user_id, int product_id);
Status store_record_buy(Store *store, int user_id, int product_id);

void store_list_users(const Store *store);
void store_list_products(const Store *store);

/* Load a built-in demo catalog with interactions. */
Status store_load_demo(Store *store);

#endif /* STORE_H */
