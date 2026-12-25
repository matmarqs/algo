#ifndef VEC_H
#define VEC_H

#include <stddef.h>
#include <stdlib.h>

#if defined(__GNUC__) || defined(__clang__)
#define VEC_FN static inline __attribute__((unused))
#else
#define VEC_FN static inline
#endif

#define DEFINE_VEC(Name, prefix, T) \
    typedef struct { \
        T *data; \
        int size; \
        int cap; \
    } Name; \
    \
    VEC_FN void prefix##_init(Name *v, int init_cap) { \
        if (init_cap < 16) init_cap = 16; \
        v->data = (T *)malloc((size_t)init_cap * sizeof(T)); \
        v->size = 0; \
        v->cap = init_cap; \
    } \
    \
    VEC_FN void prefix##_reset(Name *v) { \
        v->size = 0; \
    } \
    \
    VEC_FN void prefix##_free_all(Name *v) { \
        free(v->data); \
        v->data = NULL; \
        v->size = 0; \
        v->cap = 0; \
    } \
    \
    VEC_FN void prefix##_reserve(Name *v, int min_cap) { \
        if (min_cap <= v->cap) return; \
        int new_cap = v->cap < 16 ? 16 : v->cap; \
        while (new_cap < min_cap) new_cap *= 2; \
        v->data = (T *)realloc(v->data, (size_t)new_cap * sizeof(T)); \
        v->cap = new_cap; \
    } \
    \
    VEC_FN void prefix##_push(Name *v, T val) { \
        if (v->size == v->cap) { \
            v->cap *= 2; \
            v->data = (T *)realloc(v->data, (size_t)v->cap * sizeof(T)); \
        } \
        v->data[v->size++] = val; \
    } \
    \
    VEC_FN T prefix##_pop(Name *v) { \
        return v->data[--v->size]; \
    } \
    \
    VEC_FN T prefix##_top(const Name *v) { \
        return v->data[v->size - 1]; \
    } \
    \
    VEC_FN int prefix##_empty(const Name *v) { \
        return v->size == 0; \
    }

/* Universal traversal macro (mirrors dbll_each & hmap_each) */
#define vec_each(i, v) \
    for ((i) = 0; (i) < (v)->size; (i)++)

#define vec_each_rev(i, v) \
    for ((i) = (v)->size - 1; (i) >= 0; (i)--)

#endif /* VEC_H */
