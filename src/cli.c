#include "cli.h"
#include "recommender.h"

static void print_menu(void) {
    printf("\n");
    printf("========================================\n");
    printf("   Product Recommendation System\n");
    printf("   (C + DSA: Hash, Graph, Heap, List)\n");
    printf("========================================\n");
    printf("  1. Add User\n");
    printf("  2. Add Product\n");
    printf("  3. List Users\n");
    printf("  4. List Products\n");
    printf("  5. Search Product (record interest)\n");
    printf("  6. Buy Product\n");
    printf("  7. View User History\n");
    printf("  8. Get Recommendations\n");
    printf("  9. Load Demo Data\n");
    printf("  0. Exit\n");
    printf("----------------------------------------\n");
}

static void cmd_add_user(Store *store) {
    char name[MAX_NAME_LEN];
    if (!read_string("User name: ", name, sizeof(name))) {
        printf("Invalid name.\n");
        return;
    }
    int id = store_add_user(store, 0, name);
    if (id < 0) {
        printf("Failed to add user (error %d).\n", id);
        return;
    }
    printf("Added user '%s' with ID %d.\n", name, id);
}

static void cmd_add_product(Store *store) {
    char name[MAX_NAME_LEN];
    char category[MAX_CATEGORY_LEN];
    char tags[MAX_TAGS_LEN];
    double price;

    if (!read_string("Product name: ", name, sizeof(name))) {
        printf("Invalid name.\n");
        return;
    }
    if (!read_string("Category: ", category, sizeof(category))) {
        printf("Invalid category.\n");
        return;
    }
    if (!read_double("Price: ", &price) || price < 0) {
        printf("Invalid price.\n");
        return;
    }
    printf("Tags (optional, space-separated, empty ok): ");
    fflush(stdout);
    if (!read_line(tags, sizeof(tags))) tags[0] = '\0';

    int id = store_add_product(store, 0, name, category, price, tags);
    if (id < 0) {
        printf("Failed to add product (error %d).\n", id);
        return;
    }
    printf("Added product '%s' with ID %d.\n", name, id);
}

static void cmd_search(Store *store) {
    int uid, pid;
    if (!read_int("User ID: ", &uid) || !read_int("Product ID: ", &pid)) {
        printf("Invalid input.\n");
        return;
    }
    Status st = store_record_search(store, uid, pid);
    if (st == STATUS_NOT_FOUND) {
        printf("User or product not found.\n");
        return;
    }
    if (st != STATUS_OK) {
        printf("Search failed.\n");
        return;
    }
    Product *p = store_get_product(store, pid);
    printf("Recorded search: user %d searched '%s' (ID %d).\n",
           uid, p ? p->name : "?", pid);
    printf("Co-occurrence graph updated with other recent searches.\n");
}

static void cmd_buy(Store *store) {
    int uid, pid;
    if (!read_int("User ID: ", &uid) || !read_int("Product ID: ", &pid)) {
        printf("Invalid input.\n");
        return;
    }
    Status st = store_record_buy(store, uid, pid);
    if (st == STATUS_NOT_FOUND) {
        printf("User or product not found.\n");
        return;
    }
    if (st != STATUS_OK) {
        printf("Buy failed.\n");
        return;
    }
    Product *p = store_get_product(store, pid);
    printf("Recorded purchase: user %d bought '%s' (ID %d).\n",
           uid, p ? p->name : "?", pid);
    printf("Co-occurrence graph updated with other purchases.\n");
}

static void cmd_history(Store *store) {
    int uid;
    if (!read_int("User ID: ", &uid)) {
        printf("Invalid input.\n");
        return;
    }
    User *u = store_get_user(store, uid);
    if (!u) {
        printf("User not found.\n");
        return;
    }
    user_print_history(u);

    printf("  Purchase details:\n");
    if (list_length(&u->purchase_history) == 0) {
        printf("    (none)\n");
    } else {
        for (ListNode *cur = u->purchase_history.head; cur; cur = cur->next) {
            Product *p = store_get_product(store, cur->value);
            if (p) product_print(p);
            else printf("    [ID %d] (missing)\n", cur->value);
        }
    }
}

static void cmd_recommend(Store *store) {
    int uid, k = DEFAULT_TOP_K;
    if (!read_int("User ID: ", &uid)) {
        printf("Invalid input.\n");
        return;
    }
    printf("How many recommendations? [%d]: ", DEFAULT_TOP_K);
    fflush(stdout);
    char buf[MAX_LINE_LEN];
    if (read_line(buf, sizeof(buf)) && buf[0] != '\0') {
        int parsed = 0;
        if (sscanf(buf, "%d", &parsed) == 1 && parsed > 0) k = parsed;
    }
    if (k > 50) k = 50;

    Recommendation *recs = (Recommendation *)malloc((size_t)k * sizeof(Recommendation));
    if (!recs) {
        printf("Out of memory.\n");
        return;
    }

    int n = recommend(store, uid, k, recs);
    if (n == STATUS_NOT_FOUND) {
        printf("User not found.\n");
        free(recs);
        return;
    }
    if (n < 0) {
        printf("Recommendation failed.\n");
        free(recs);
        return;
    }
    if (n == 0) {
        printf("No recommendations available (add products / interactions first).\n");
        free(recs);
        return;
    }

    User *u = store_get_user(store, uid);
    printf("\n=== Top %d recommendations for %s (ID %d) ===\n",
           n, u ? u->name : "?", uid);
    printf("Hybrid score = %.1f*graph + %.1f*collab + %.1f*category\n\n",
           ALPHA_GRAPH, BETA_COLLAB, GAMMA_CATEGORY);

    for (int i = 0; i < n; i++) {
        recommendation_print(store, &recs[i], i + 1);
    }
    free(recs);
}

static void cmd_demo(Store *store) {
    if (hash_size(store->products) > 0 || hash_size(store->users) > 0) {
        printf("Store already has data. Demo load will skip duplicate IDs.\n");
    }
    if (store_load_demo(store) != STATUS_OK) {
        printf("Failed to load demo data.\n");
        return;
    }
    printf("Demo data loaded.\n");
    printf("  Users: Alice(1), Bob(2), Carol(3), Dave(4), Eve(5)\n");
    printf("  Products: 1-12 across Electronics, Books, Sports, Clothing\n");
    printf("Try: option 8 with User ID 1 (Alice) for recommendations.\n");
}

void cli_run(Store *store) {
    char line[MAX_LINE_LEN];
    printf("Welcome! Tip: choose 9 to load demo data, then 8 for recommendations.\n");

    for (;;) {
        print_menu();
        printf("Choice: ");
        fflush(stdout);
        if (!read_line(line, sizeof(line))) {
            printf("\nEOF — exiting.\n");
            break;
        }
        if (line[0] == '\0') continue;

        int choice = -1;
        if (sscanf(line, "%d", &choice) != 1) {
            printf("Please enter a number from the menu.\n");
            continue;
        }

        switch (choice) {
            case 1: cmd_add_user(store); break;
            case 2: cmd_add_product(store); break;
            case 3: store_list_users(store); break;
            case 4: store_list_products(store); break;
            case 5: cmd_search(store); break;
            case 6: cmd_buy(store); break;
            case 7: cmd_history(store); break;
            case 8: cmd_recommend(store); break;
            case 9: cmd_demo(store); break;
            case 0:
                printf("Goodbye.\n");
                return;
            default:
                printf("Unknown option.\n");
                break;
        }
    }
}
