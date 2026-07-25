#include "graph.h"

static void free_adj(void *p) {
    GraphAdj *adj = (GraphAdj *)p;
    if (!adj) return;
    GraphEdge *e = adj->head;
    while (e) {
        GraphEdge *next = e->next;
        free(e);
        e = next;
    }
    free(adj);
}

Graph *graph_create(void) {
    Graph *g = (Graph *)malloc(sizeof(Graph));
    if (!g) return NULL;
    g->nodes = hash_create(HASH_BUCKETS, free_adj);
    if (!g->nodes) {
        free(g);
        return NULL;
    }
    return g;
}

void graph_destroy(Graph *g) {
    if (!g) return;
    hash_destroy(g->nodes);
    free(g);
}

static GraphAdj *get_or_create_adj(Graph *g, int node_id) {
    GraphAdj *adj = (GraphAdj *)hash_get(g->nodes, node_id);
    if (adj) return adj;
    adj = (GraphAdj *)calloc(1, sizeof(GraphAdj));
    if (!adj) return NULL;
    if (hash_put(g->nodes, node_id, adj) != STATUS_OK) {
        free(adj);
        return NULL;
    }
    return adj;
}

Status graph_add_node(Graph *g, int node_id) {
    if (!get_or_create_adj(g, node_id)) return STATUS_ERR;
    return STATUS_OK;
}

/* Add delta to directed edge u -> v (internal). */
static Status add_directed(Graph *g, int u, int v, double delta) {
    GraphAdj *adj = get_or_create_adj(g, u);
    if (!adj) return STATUS_ERR;

    for (GraphEdge *e = adj->head; e; e = e->next) {
        if (e->to == v) {
            e->weight += delta;
            return STATUS_OK;
        }
    }

    GraphEdge *edge = (GraphEdge *)malloc(sizeof(GraphEdge));
    if (!edge) return STATUS_ERR;
    edge->to = v;
    edge->weight = delta;
    edge->next = adj->head;
    adj->head = edge;
    adj->degree++;
    if (!get_or_create_adj(g, v)) return STATUS_ERR;
    return STATUS_OK;
}

Status graph_add_edge_weight(Graph *g, int u, int v, double delta) {
    if (u == v) return STATUS_OK;
    if (add_directed(g, u, v, delta) != STATUS_OK) return STATUS_ERR;
    if (add_directed(g, v, u, delta) != STATUS_OK) return STATUS_ERR;
    return STATUS_OK;
}

GraphEdge *graph_neighbors(const Graph *g, int node_id) {
    GraphAdj *adj = (GraphAdj *)hash_get(g->nodes, node_id);
    if (!adj) return NULL;
    return adj->head;
}

int graph_degree(const Graph *g, int node_id) {
    GraphAdj *adj = (GraphAdj *)hash_get(g->nodes, node_id);
    if (!adj) return 0;
    return adj->degree;
}

double graph_strength(const Graph *g, int node_id) {
    GraphAdj *adj = (GraphAdj *)hash_get(g->nodes, node_id);
    if (!adj) return 0.0;
    double sum = 0.0;
    for (GraphEdge *e = adj->head; e; e = e->next) sum += e->weight;
    return sum;
}

typedef struct {
    GraphNodeVisitFn fn;
    void *userdata;
} GraphForEachCtx;

static bool graph_foreach_adapter(int key, void *value, void *userdata) {
    GraphForEachCtx *ctx = (GraphForEachCtx *)userdata;
    return ctx->fn(key, (GraphAdj *)value, ctx->userdata);
}

void graph_foreach_node(const Graph *g, GraphNodeVisitFn fn, void *userdata) {
    GraphForEachCtx ctx;
    ctx.fn = fn;
    ctx.userdata = userdata;
    hash_foreach(g->nodes, graph_foreach_adapter, &ctx);
}
