#ifndef HEAP_H
#define HEAP_H

#include <stddef.h>
#include <stdlib.h>

#if defined(__GNUC__) || defined(__clang__)
#define HEAP_FN static inline __attribute__((unused))
#else
#define HEAP_FN static inline
#endif

/* Built-in comparator expressions (return non-zero if 'a' has higher priority than 'b') */
#define HEAP_MIN_CMP(a, b) ((a) < (b))
#define HEAP_MAX_CMP(a, b) ((a) > (b))

/* Generic Binary Heap: HIGHER_PRIORITY(a, b) must evaluate to true when 'a' should sit above 'b' */
#define DEFINE_HEAP(Name, prefix, T, HIGHER_PRIORITY) \
    typedef struct { \
        T *data; \
        int size; \
        int cap; \
    } Name; \
    \
    HEAP_FN void prefix##_init(Name *h, int init_cap) { \
        if (init_cap < 16) init_cap = 16; \
        h->data = (T *)malloc((size_t)init_cap * sizeof(T)); \
        h->size = 0; \
        h->cap = init_cap; \
    } \
    \
    HEAP_FN void prefix##_reset(Name *h) { \
        h->size = 0; \
    } \
    \
    HEAP_FN void prefix##_free_all(Name *h) { \
        free(h->data); \
        h->data = NULL; \
        h->size = 0; \
        h->cap = 0; \
    } \
    \
    HEAP_FN void prefix##_sift_up(Name *h, int i) { \
        T val = h->data[i]; \
        while (i > 0) { \
            int p = (i - 1) >> 1; \
            if (HIGHER_PRIORITY(val, h->data[p])) { \
                h->data[i] = h->data[p]; \
                i = p; \
            } else { \
                break; \
            } \
        } \
        h->data[i] = val; \
    } \
    \
    HEAP_FN void prefix##_sift_down(Name *h, int i) { \
        T val = h->data[i]; \
        int half = h->size >> 1; \
        while (i < half) { \
            int best = (i << 1) + 1; \
            int r = best + 1; \
            if (r < h->size && HIGHER_PRIORITY(h->data[r], h->data[best])) { \
                best = r; \
            } \
            if (!HIGHER_PRIORITY(h->data[best], val)) break; \
            h->data[i] = h->data[best]; \
            i = best; \
        } \
        h->data[i] = val; \
    } \
    \
    HEAP_FN void prefix##_push(Name *h, T val) { \
        if (h->size == h->cap) { \
            h->cap *= 2; \
            h->data = (T *)realloc(h->data, (size_t)h->cap * sizeof(T)); \
        } \
        int idx = h->size++; \
        h->data[idx] = val; \
        prefix##_sift_up(h, idx); \
    } \
    \
    HEAP_FN T prefix##_pop(Name *h) { \
        T top = h->data[0]; \
        int last = --h->size; \
        if (last > 0) { \
            h->data[0] = h->data[last]; \
            prefix##_sift_down(h, 0); \
        } \
        return top; \
    } \
    \
    HEAP_FN T prefix##_top(const Name *h) { \
        return h->data[0]; \
    } \
    \
    HEAP_FN int prefix##_empty(const Name *h) { \
        return h->size == 0; \
    } \
    \
    /* Floyd's O(N) heap construction from an existing array */ \
    HEAP_FN void prefix##_build(Name *h, const T *arr, int n) { \
        if (n > h->cap) { \
            int new_cap = h->cap < 16 ? 16 : h->cap; \
            while (new_cap < n) new_cap *= 2; \
            h->data = (T *)realloc(h->data, (size_t)new_cap * sizeof(T)); \
            h->cap = new_cap; \
        } \
        for (int i = 0; i < n; i++) h->data[i] = arr[i]; \
        h->size = n; \
        for (int i = (n >> 1) - 1; i >= 0; i--) { \
            prefix##_sift_down(h, i); \
        } \
    }

/* One-liner shorthands for standard min/max heaps */
#define DEFINE_MIN_HEAP(Name, prefix, T) DEFINE_HEAP(Name, prefix, T, HEAP_MIN_CMP)
#define DEFINE_MAX_HEAP(Name, prefix, T) DEFINE_HEAP(Name, prefix, T, HEAP_MAX_CMP)

#endif /* HEAP_H */
