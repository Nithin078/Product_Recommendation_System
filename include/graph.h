#ifndef GRAPH_H
#define GRAPH_H

#include "common.h"
#include "hash_table.h"

/* Weighted undirected graph via adjacency lists.
 * Nodes are integer IDs (product IDs). Stored as:
 *   node_id -> EdgeList* inside a hash table.
 */

typedef struct GraphEdge {
    int to;
    double weight;
    struct GraphEdge *next;
} GraphEdge;

typedef struct {
    GraphEdge *head;
    int degree; /* number of incident edges */
} GraphAdj;

typedef struct {
    HashTable *nodes; /* key: node id, value: GraphAdj* */
} Graph;

Graph *graph_create(void);
void graph_destroy(Graph *g);

/* Ensure node exists (empty adjacency). */
Status graph_add_node(Graph *g, int node_id);

/* Add delta to undirected edge (u,v). Creates nodes/edges as needed. */
Status graph_add_edge_weight(Graph *g, int u, int v, double delta);

/* Get adjacency list head for node (NULL if missing / isolated unknown). */
GraphEdge *graph_neighbors(const Graph *g, int node_id);

int graph_degree(const Graph *g, int node_id);

/* Sum of edge weights incident to node (popularity proxy). */
double graph_strength(const Graph *g, int node_id);

typedef bool (*GraphNodeVisitFn)(int node_id, GraphAdj *adj, void *userdata);
void graph_foreach_node(const Graph *g, GraphNodeVisitFn fn, void *userdata);

#endif /* GRAPH_H */
