#ifndef PRODUCT_H
#define PRODUCT_H

#include "common.h"

typedef struct {
    int id;
    char name[MAX_NAME_LEN];
    char category[MAX_CATEGORY_LEN];
    double price;
    char tags[MAX_TAGS_LEN];
} Product;

Product *product_create(int id, const char *name, const char *category,
                        double price, const char *tags);
void product_destroy(void *p); /* HashValueFreeFn compatible */
void product_print(const Product *p);

#endif /* PRODUCT_H */
