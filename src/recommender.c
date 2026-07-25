#include "recommender.h"
#include "heap.h"

typedef struct {
    double graph;
    double collab;
    double category;
} ScoreParts;

static void free_score_parts(void *p) {
    free(p);
}

static ScoreParts *get_or_create_score(HashTable *scores, int product_id) {
    ScoreParts *sp = (ScoreParts *)hash_get(scores, product_id);
    if (sp) return sp;
    sp = (ScoreParts *)calloc(1, sizeof(ScoreParts));
    if (!sp) return NULL;
    if (hash_put(scores, product_id, sp) != STATUS_OK) {
        free(sp);
        return NULL;
    }
    return sp;
}

/* ---- Graph signal: neighbors of an interacted product ---- */

typedef struct {
    HashTable *scores;
    Store *store;
    User *user;
} GraphAccCtx;

static bool accumulate_graph_from_product(int product_id, void *userdata) {
    GraphAccCtx *ctx = (GraphAccCtx *)userdata;
    GraphEdge *e = graph_neighbors(ctx->store->co_graph, product_id);
    for (; e; e = e->next) {
        if (list_contains(&ctx->user->purchase_history, e->to)) continue;
        if (!store_get_product(ctx->store, e->to)) continue;
        ScoreParts *sp = get_or_create_score(ctx->scores, e->to);
        if (sp) sp->graph += e->weight;
    }
    return true;
}

/* ---- Collaborative filtering (Jaccard over purchase sets) ---- */

typedef struct {
    Store *store;
    User *target;
    HashTable *scores;
} CollabCtx;

static bool collab_visit_user(int key, void *value, void *userdata) {
    CollabCtx *c = (CollabCtx *)userdata;
    User *other = (User *)value;
    (void)key;

    if (other->id == c->target->id) return true;
    if (list_length(&other->purchase_history) == 0) return true;

    double sim = list_jaccard(&c->target->purchase_history, &other->purchase_history);
    if (sim <= 0.0) return true;

    for (ListNode *cur = other->purchase_history.head; cur; cur = cur->next) {
        if (list_contains(&c->target->purchase_history, cur->value)) continue;
        if (!store_get_product(c->store, cur->value)) continue;
        ScoreParts *sp = get_or_create_score(c->scores, cur->value);
        if (sp) sp->collab += sim;
    }
    return true;
}

/* ---- Category affinity ---- */

static int category_hit_count(const User *user, const Store *store, const char *category) {
    int hits = 0;
    for (ListNode *cur = user->purchase_history.head; cur; cur = cur->next) {
        Product *p = store_get_product(store, cur->value);
        if (p && strcmp(p->category, category) == 0) hits++;
    }
    for (ListNode *cur = user->search_history.head; cur; cur = cur->next) {
        Product *p = store_get_product(store, cur->value);
        if (p && strcmp(p->category, category) == 0) hits++;
    }
    return hits;
}

typedef struct {
    Store *store;
    User *user;
    HashTable *scores;
} CatCtx;

static bool category_visit_product(int key, void *value, void *userdata) {
    CatCtx *c = (CatCtx *)userdata;
    Product *p = (Product *)value;
    (void)key;

    if (list_contains(&c->user->purchase_history, p->id)) return true;

    int hits = category_hit_count(c->user, c->store, p->category);
    if (hits <= 0) return true;

    ScoreParts *sp = get_or_create_score(c->scores, p->id);
    if (sp) sp->category += (double)hits;
    return true;
}

/* ---- Popularity fallback for cold start ---- */

typedef struct {
    HashTable *scores;
    Store *store;
    User *user;
} PopCtx;

static bool popularity_visit_product(int key, void *value, void *userdata) {
    PopCtx *c = (PopCtx *)userdata;
    Product *p = (Product *)value;
    (void)key;

    if (list_contains(&c->user->purchase_history, p->id)) return true;

    double strength = graph_strength(c->store->co_graph, p->id);
    ScoreParts *sp = get_or_create_score(c->scores, p->id);
    if (!sp) return true;

    /* Only apply pure popularity if nothing else scored this product */
    if (sp->graph == 0.0 && sp->collab == 0.0 && sp->category == 0.0) {
        sp->graph += (strength > 0.0) ? strength * 0.1 : 0.01;
    }
    return true;
}

/* ---- Push scored candidates into max-heap ---- */

typedef struct {
    MaxHeap *heap;
} HeapBuildCtx;

static bool push_scored(int key, void *value, void *userdata) {
    HeapBuildCtx *c = (HeapBuildCtx *)userdata;
    ScoreParts *sp = (ScoreParts *)value;
    double total = ALPHA_GRAPH * sp->graph
                 + BETA_COLLAB * sp->collab
                 + GAMMA_CATEGORY * sp->category;
    if (total > 0.0) {
        heap_push(c->heap, key, total);
    }
    return true;
}

static bool already_recommended(const Recommendation *out, int count, int product_id) {
    for (int i = 0; i < count; i++) {
        if (out[i].product_id == product_id) return true;
    }
    return false;
}

typedef struct {
    MaxHeap *heap;
    Store *store;
    User *user;
    Recommendation *out;
    int out_count;
} FillCtx;

static bool fill_visit_product(int key, void *value, void *userdata) {
    FillCtx *c = (FillCtx *)userdata;
    Product *p = (Product *)value;
    if (list_contains(&c->user->purchase_history, p->id)) return true;
    if (already_recommended(c->out, c->out_count, p->id)) return true;
    double s = graph_strength(c->store->co_graph, p->id);
    if (s <= 0.0) s = 0.01;
    heap_push(c->heap, key, s);
    return true;
}

int recommend(Store *store, int user_id, int k, Recommendation *out) {
    if (!store || !out || k <= 0) return STATUS_ERR;

    User *user = store_get_user(store, user_id);
    if (!user) return STATUS_NOT_FOUND;

    HashTable *scores = hash_create(HASH_BUCKETS, free_score_parts);
    if (!scores) return STATUS_ERR;

    /* 1) Co-occurrence graph signal */
    GraphAccCtx gctx;
    gctx.scores = scores;
    gctx.store = store;
    gctx.user = user;
    list_foreach(&user->purchase_history, accumulate_graph_from_product, &gctx);
    list_foreach(&user->search_history, accumulate_graph_from_product, &gctx);

    /* 2) User-based collaborative filtering */
    CollabCtx cctx;
    cctx.store = store;
    cctx.target = user;
    cctx.scores = scores;
    hash_foreach(store->users, collab_visit_user, &cctx);

    /* 3) Category affinity */
    CatCtx cat;
    cat.store = store;
    cat.user = user;
    cat.scores = scores;
    hash_foreach(store->products, category_visit_product, &cat);

    /* 4) Cold start / sparse fallback: popularity on unpurchased products */
    bool no_history = list_length(&user->purchase_history) == 0
                   && list_length(&user->search_history) == 0;
    if (no_history || hash_size(scores) == 0) {
        PopCtx pctx;
        pctx.scores = scores;
        pctx.store = store;
        pctx.user = user;
        hash_foreach(store->products, popularity_visit_product, &pctx);
    }

    MaxHeap *heap = heap_create(hash_size(store->products) + 8);
    if (!heap) {
        hash_destroy(scores);
        return STATUS_ERR;
    }

    HeapBuildCtx hb;
    hb.heap = heap;
    hash_foreach(scores, push_scored, &hb);

    int count = 0;
    while (count < k && !heap_is_empty(heap)) {
        HeapItem item;
        if (heap_pop(heap, &item) != STATUS_OK) break;
        if (list_contains(&user->purchase_history, item.product_id)) continue;
        if (!store_get_product(store, item.product_id)) continue;
        if (already_recommended(out, count, item.product_id)) continue;

        ScoreParts *sp = (ScoreParts *)hash_get(scores, item.product_id);
        out[count].product_id = item.product_id;
        out[count].score = item.score;
        out[count].graph_score = sp ? sp->graph : 0.0;
        out[count].collab_score = sp ? sp->collab : 0.0;
        out[count].category_score = sp ? sp->category : 0.0;
        count++;
    }

    /* Fill remaining slots with unpurchased products by popularity */
    if (count < k) {
        MaxHeap *fill = heap_create(hash_size(store->products) + 8);
        if (fill) {
            FillCtx fc;
            fc.heap = fill;
            fc.store = store;
            fc.user = user;
            fc.out = out;
            fc.out_count = count;
            hash_foreach(store->products, fill_visit_product, &fc);

            while (count < k && !heap_is_empty(fill)) {
                HeapItem item;
                if (heap_pop(fill, &item) != STATUS_OK) break;
                if (list_contains(&user->purchase_history, item.product_id)) continue;
                if (already_recommended(out, count, item.product_id)) continue;
                if (!store_get_product(store, item.product_id)) continue;

                ScoreParts *sp = (ScoreParts *)hash_get(scores, item.product_id);
                out[count].product_id = item.product_id;
                out[count].score = item.score;
                out[count].graph_score = sp ? sp->graph : item.score;
                out[count].collab_score = sp ? sp->collab : 0.0;
                out[count].category_score = sp ? sp->category : 0.0;
                count++;
            }
            heap_destroy(fill);
        }
    }

    heap_destroy(heap);
    hash_destroy(scores);
    return count;
}

void recommendation_print(const Store *store, const Recommendation *rec, int rank) {
    Product *p = store_get_product(store, rec->product_id);
    if (!p) {
        printf("  %2d. [ID %d] (missing)  score=%.3f\n", rank, rec->product_id, rec->score);
        return;
    }
    printf("  %2d. [ID %d] %-22s (%s)  $%.2f\n",
           rank, p->id, p->name, p->category, p->price);
    printf("      total=%.3f  [graph=%.3f  collab=%.3f  category=%.3f]\n",
           rec->score, rec->graph_score, rec->collab_score, rec->category_score);
}
