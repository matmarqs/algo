#ifndef DBLL_H
#define DBLL_H

#include <stddef.h>
#include <stdlib.h>

#if defined(__GNUC__) || defined(__clang__)
#define DBLL_FN static inline __attribute__((unused))
#else
#define DBLL_FN static inline
#endif

#define DEFINE_DBLL(Name, prefix, T) \
    typedef struct { \
        T *data; \
        int *prev; \
        int *next; \
        int cap; \
        int used; \
        int free_head; \
        int size; \
    } Name; \
    \
    DBLL_FN void prefix##_init(Name *l, int init_cap) { \
        if (init_cap < 16) init_cap = 16; \
        l->cap = init_cap + 1; \
        l->data = (T *)malloc((size_t)l->cap * sizeof(T)); \
        l->prev = (int *)malloc((size_t)l->cap * sizeof(int)); \
        l->next = (int *)malloc((size_t)l->cap * sizeof(int)); \
        l->used = 1; \
        l->free_head = 0; \
        l->size = 0; \
        l->prev[0] = 0; \
        l->next[0] = 0; \
    } \
    \
    DBLL_FN void prefix##_reset(Name *l) { \
        l->used = 1; \
        l->free_head = 0; \
        l->size = 0; \
        l->prev[0] = 0; \
        l->next[0] = 0; \
    } \
    \
    DBLL_FN void prefix##_free_all(Name *l) { \
        free(l->data); \
        free(l->prev); \
        free(l->next); \
        l->data = NULL; \
        l->prev = NULL; \
        l->next = NULL; \
        l->cap = 0; \
        l->used = 1; \
        l->free_head = 0; \
        l->size = 0; \
    } \
    \
    DBLL_FN int prefix##_alloc(Name *l, T val) { \
        int idx; \
        if (l->free_head != 0) { \
            idx = l->free_head; \
            l->free_head = l->next[idx]; \
        } else { \
            if (l->used == l->cap) { \
                l->cap *= 2; \
                l->data = (T *)realloc(l->data, (size_t)l->cap * sizeof(T)); \
                l->prev = (int *)realloc(l->prev, (size_t)l->cap * sizeof(int)); \
                l->next = (int *)realloc(l->next, (size_t)l->cap * sizeof(int)); \
            } \
            idx = l->used++; \
        } \
        l->data[idx] = val; \
        return idx; \
    } \
    \
    DBLL_FN int prefix##_insert_after(Name *l, int pos, T val) { \
        if (pos < 0 || pos >= l->used || l->prev[pos] == -1) return -1; \
        int idx = prefix##_alloc(l, val); \
        int nxt = l->next[pos]; \
        l->prev[idx] = pos; \
        l->next[idx] = nxt; \
        l->next[pos] = idx; \
        l->prev[nxt] = idx; \
        l->size++; \
        return idx; \
    } \
    \
    DBLL_FN int prefix##_insert_before(Name *l, int pos, T val) { \
        return prefix##_insert_after(l, l->prev[pos], val); \
    } \
    \
    DBLL_FN int prefix##_push_back(Name *l, T val) { \
        return prefix##_insert_after(l, l->prev[0], val); \
    } \
    \
    DBLL_FN int prefix##_push_front(Name *l, T val) { \
        return prefix##_insert_after(l, 0, val); \
    } \
    \
    DBLL_FN void prefix##_del(Name *l, int idx) { \
        if (idx <= 0 || idx >= l->used || l->prev[idx] == -1) return; \
        int prv = l->prev[idx]; \
        int nxt = l->next[idx]; \
        l->next[prv] = nxt; \
        l->prev[nxt] = prv; \
        l->prev[idx] = -1; \
        l->next[idx] = l->free_head; \
        l->free_head = idx; \
        l->size--; \
    } \
    \
    DBLL_FN void prefix##_move_after(Name *l, int pos, int idx) { \
        if (idx <= 0 || idx >= l->used || l->prev[idx] == -1) return; \
        if (pos < 0 || pos >= l->used || l->prev[pos] == -1) return; \
        if (idx == pos || l->next[pos] == idx) return; \
        int prv = l->prev[idx]; \
        int nxt = l->next[idx]; \
        l->next[prv] = nxt; \
        l->prev[nxt] = prv; \
        int pos_nxt = l->next[pos]; \
        l->prev[idx] = pos; \
        l->next[idx] = pos_nxt; \
        l->next[pos] = idx; \
        l->prev[pos_nxt] = idx; \
    } \
    \
    DBLL_FN void prefix##_move_front(Name *l, int idx) { \
        prefix##_move_after(l, 0, idx); \
    } \
    \
    DBLL_FN void prefix##_move_back(Name *l, int idx) { \
        prefix##_move_after(l, l->prev[0], idx); \
    } \
    \
    DBLL_FN T prefix##_pop_front(Name *l) { \
        int idx = l->next[0]; \
        T val = l->data[idx]; \
        prefix##_del(l, idx); \
        return val; \
    } \
    \
    DBLL_FN T prefix##_pop_back(Name *l) { \
        int idx = l->prev[0]; \
        T val = l->data[idx]; \
        prefix##_del(l, idx); \
        return val; \
    } \
    \
    DBLL_FN int prefix##_front(const Name *l) { \
        return l->next[0]; \
    } \
    \
    DBLL_FN int prefix##_back(const Name *l) { \
        return l->prev[0]; \
    } \
    \
    DBLL_FN int prefix##_empty(const Name *l) { \
        return l->size == 0; \
    }

/* Traversal Macros */
#define dbll_each(idx, l) \
    for ((idx) = (l)->next[0]; (idx) != 0; (idx) = (l)->next[idx])

#define dbll_each_rev(idx, l) \
    for ((idx) = (l)->prev[0]; (idx) != 0; (idx) = (l)->prev[idx])

#define dbll_each_safe(idx, tmp, l) \
    for ((idx) = (l)->next[0], (tmp) = (l)->next[idx]; \
         (idx) != 0; \
         (idx) = (tmp), (tmp) = (l)->next[idx])

#define dbll_each_rev_safe(idx, tmp, l) \
    for ((idx) = (l)->prev[0], (tmp) = (l)->prev[idx]; \
         (idx) != 0; \
         (idx) = (tmp), (tmp) = (l)->prev[idx])

#endif /* DBLL_H */
