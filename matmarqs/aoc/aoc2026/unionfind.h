#ifndef UNIONFIND_H
#define UNIONFIND_H

#include <stdlib.h>
#include <stdbool.h>
#include <assert.h>

#define DEFINE_UNIONFIND(prefix, name) \
    \
    typedef struct { \
        int *rank; \
        int *parent; \
        int capacity; \
    } name; \
    \
    static void prefix##_resize(name *u_f, int new_capacity) { \
        int *new_rank = (int *)realloc(u_f->rank, new_capacity * sizeof(int)); \
        int *new_parent = (int *)realloc(u_f->parent, new_capacity * sizeof(int)); \
        u_f->rank = new_rank; \
        u_f->parent = new_parent; \
        u_f->capacity = new_capacity; \
    } \
    \
    void prefix##_ensure_capacity(name *u_f, int i) { \
        if (i >= u_f->capacity) { \
            int new_capacity = (i + 1) * 2; \
            prefix##_resize(u_f, new_capacity); \
        } \
    } \
    \
    name *prefix##_init(int initial_capacity) { \
        name *u_f = (name *)malloc(sizeof(name)); \
        u_f->rank = (int *)malloc(initial_capacity * sizeof(int)); \
        u_f->parent = (int *)malloc(initial_capacity * sizeof(int)); \
        u_f->capacity = initial_capacity; \
        return u_f; \
    } \
    \
    void prefix##_free(name *u_f) { \
        free(u_f->rank); \
        free(u_f->parent); \
        free(u_f); \
    } \
    \
    void prefix##_makeset(name *u_f, int i) { \
        prefix##_ensure_capacity(u_f, i); \
        u_f->parent[i] = i; \
        u_f->rank[i] = 0; \
    } \
    \
    int prefix##_find(name *u_f, int i) { \
        assert(0 <= i && i < u_f->capacity); \
        while (i != u_f->parent[i]) { \
            u_f->parent[i] = u_f->parent[u_f->parent[i]]; \
            i = u_f->parent[i]; \
        } \
        return i; \
    } \
    \
    bool prefix##_sameset(name *u_f, int i, int j) { \
        return prefix##_find(u_f, i) == prefix##_find(u_f, j); \
    } \
    \
    void prefix##_union(name *u_f, int i, int j) { \
        int i_id = prefix##_find(u_f, i); \
        int j_id = prefix##_find(u_f, j); \
        if (i_id == j_id) return; \
        if (u_f->rank[i_id] > u_f->rank[j_id]) { \
            u_f->parent[j_id] = i_id; \
        } else { \
            u_f->parent[i_id] = j_id; \
            if (u_f->rank[i_id] == u_f->rank[j_id]) { \
                u_f->rank[j_id]++; \
            } \
        } \
    }

#endif // UNIONFIND_H
