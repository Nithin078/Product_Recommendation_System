#include "product.h"

Product *product_create(int id, const char *name, const char *category,
                        double price, const char *tags) {
    Product *p = (Product *)malloc(sizeof(Product));
    if (!p) return NULL;
    p->id = id;
    str_copy(p->name, sizeof(p->name), name ? name : "");
    str_copy(p->category, sizeof(p->category), category ? category : "");
    p->price = price;
    str_copy(p->tags, sizeof(p->tags), tags ? tags : "");
    return p;
}

void product_destroy(void *p) {
    free(p);
}

void product_print(const Product *p) {
    if (!p) return;
    printf("  [ID %d] %-24s | %-12s | $%8.2f | %s\n",
           p->id, p->name, p->category, p->price,
           p->tags[0] ? p->tags : "-");
}
