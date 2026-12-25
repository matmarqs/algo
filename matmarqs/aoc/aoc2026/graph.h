#ifndef GRAPH_H
#define GRAPH_H

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#define GRAPH_FN static inline __attribute__((unused))
#else
#define GRAPH_FN static inline
#endif

/* =========================================================================
 * 1. Unweighted Graph / Tree (Zero weight memory overhead)
 * ========================================================================= */

typedef struct {
    int *head;     /* head[u] = first outgoing edge index of vertex u (-1 = none) */
    int *to;       /* to[e]   = destination vertex of edge e */
    int *next;     /* next[e] = next outgoing edge index from same source (-1 = end) */
    int v_cap;
    int e_cap;
    int edge_cnt;
} Graph;

GRAPH_FN void graph_init(Graph *g, int max_v, int max_e) {
    if (max_v < 16) max_v = 16;
    if (max_e < 16) max_e = 16;
    g->v_cap = max_v + 1;
    g->e_cap = max_e;
    g->edge_cnt = 0;
    g->head = (int *)malloc((size_t)g->v_cap * sizeof(int));
    g->to   = (int *)malloc((size_t)g->e_cap * sizeof(int));
    g->next = (int *)malloc((size_t)g->e_cap * sizeof(int));
    memset(g->head, -1, (size_t)g->v_cap * sizeof(int));
}

GRAPH_FN void graph_reset(Graph *g, int v) {
    if (v + 1 > g->v_cap) {
        int new_v = g->v_cap < 16 ? 16 : g->v_cap;
        while (new_v < v + 1) new_v *= 2;
        g->head = (int *)realloc(g->head, (size_t)new_v * sizeof(int));
        g->v_cap = new_v;
    }
    memset(g->head, -1, (size_t)(v + 1) * sizeof(int));
    g->edge_cnt = 0;
}

GRAPH_FN void graph_free_all(Graph *g) {
    free(g->head);
    free(g->to);
    free(g->next);
    g->head = NULL;
    g->to = NULL;
    g->next = NULL;
    g->v_cap = 0;
    g->e_cap = 0;
    g->edge_cnt = 0;
}

GRAPH_FN void __graph_ensure_v(Graph *g, int u) {
    if (u < g->v_cap) return;
    int old_v = g->v_cap;
    int new_v = old_v < 16 ? 16 : old_v;
    while (new_v <= u) new_v *= 2;
    g->head = (int *)realloc(g->head, (size_t)new_v * sizeof(int));
    memset(g->head + old_v, -1, (size_t)(new_v - old_v) * sizeof(int));
    g->v_cap = new_v;
}

/* Add directed edge u -> v; returns edge index e */
GRAPH_FN int graph_add_dir(Graph *g, int u, int v) {
    int max_uv = u > v ? u : v;
    if (max_uv >= g->v_cap) __graph_ensure_v(g, max_uv);
    if (g->edge_cnt == g->e_cap) {
        g->e_cap *= 2;
        g->to   = (int *)realloc(g->to,   (size_t)g->e_cap * sizeof(int));
        g->next = (int *)realloc(g->next, (size_t)g->e_cap * sizeof(int));
    }
    int e = g->edge_cnt++;
    g->to[e] = v;
    g->next[e] = g->head[u];
    g->head[u] = e;
    return e;
}

/* Add undirected edge u <-> v (creates edges e and e^1) */
GRAPH_FN void graph_add_undir(Graph *g, int u, int v) {
    graph_add_dir(g, u, v);
    graph_add_dir(g, v, u);
}

/* =========================================================================
 * 2. Weighted Graph Generator (Generic over edge weight type W: int, long long, double)
 * ========================================================================= */

#define DEFINE_WGRAPH(Name, prefix, W) \
    typedef struct { \
        int *head; \
        int *to; \
        int *next; \
        W *weight; \
        int v_cap; \
        int e_cap; \
        int edge_cnt; \
    } Name; \
    \
    GRAPH_FN void prefix##_init(Name *g, int max_v, int max_e) { \
        if (max_v < 16) max_v = 16; \
        if (max_e < 16) max_e = 16; \
        g->v_cap = max_v + 1; \
        g->e_cap = max_e; \
        g->edge_cnt = 0; \
        g->head   = (int *)malloc((size_t)g->v_cap * sizeof(int)); \
        g->to     = (int *)malloc((size_t)g->e_cap * sizeof(int)); \
        g->next   = (int *)malloc((size_t)g->e_cap * sizeof(int)); \
        g->weight = (W *)malloc((size_t)g->e_cap * sizeof(W)); \
        memset(g->head, -1, (size_t)g->v_cap * sizeof(int)); \
    } \
    \
    GRAPH_FN void prefix##_reset(Name *g, int v) { \
        if (v + 1 > g->v_cap) { \
            int new_v = g->v_cap < 16 ? 16 : g->v_cap; \
            while (new_v < v + 1) new_v *= 2; \
            g->head = (int *)realloc(g->head, (size_t)new_v * sizeof(int)); \
            g->v_cap = new_v; \
        } \
        memset(g->head, -1, (size_t)(v + 1) * sizeof(int)); \
        g->edge_cnt = 0; \
    } \
    \
    GRAPH_FN void prefix##_free_all(Name *g) { \
        free(g->head); \
        free(g->to); \
        free(g->next); \
        free(g->weight); \
        g->head = NULL; \
        g->to = NULL; \
        g->next = NULL; \
        g->weight = NULL; \
        g->v_cap = 0; \
        g->e_cap = 0; \
        g->edge_cnt = 0; \
    } \
    \
    GRAPH_FN void prefix##_ensure_v(Name *g, int u) { \
        if (u < g->v_cap) return; \
        int old_v = g->v_cap; \
        int new_v = old_v < 16 ? 16 : old_v; \
        while (new_v <= u) new_v *= 2; \
        g->head = (int *)realloc(g->head, (size_t)new_v * sizeof(int)); \
        memset(g->head + old_v, -1, (size_t)(new_v - old_v) * sizeof(int)); \
        g->v_cap = new_v; \
    } \
    \
    GRAPH_FN int prefix##_add_dir(Name *g, int u, int v, W w) { \
        int max_uv = u > v ? u : v; \
        if (max_uv >= g->v_cap) prefix##_ensure_v(g, max_uv); \
        if (g->edge_cnt == g->e_cap) { \
            g->e_cap *= 2; \
            g->to     = (int *)realloc(g->to,     (size_t)g->e_cap * sizeof(int)); \
            g->next   = (int *)realloc(g->next,   (size_t)g->e_cap * sizeof(int)); \
            g->weight = (W *)realloc(g->weight,   (size_t)g->e_cap * sizeof(W)); \
        } \
        int e = g->edge_cnt++; \
        g->to[e] = v; \
        g->weight[e] = w; \
        g->next[e] = g->head[u]; \
        g->head[u] = e; \
        return e; \
    } \
    \
    GRAPH_FN void prefix##_add_undir(Name *g, int u, int v, W w) { \
        prefix##_add_dir(g, u, v, w); \
        prefix##_add_dir(g, v, u, w); \
    }

/* Universal neighbor traversal macro (works on BOTH Graph and DEFINE_WGRAPH!) */
#define graph_each(e, u, g) \
    for ((e) = (g)->head[u]; (e) != -1; (e) = (g)->next[e])

#endif /* GRAPH_H */
