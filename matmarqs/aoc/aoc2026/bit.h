#ifndef BIT_H
#define BIT_H

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#define BIT_FN static inline __attribute__((unused))
#else
#define BIT_FN static inline
#endif

/* 1-indexed Fenwick Tree supporting indices 1..n */
typedef struct {
    long long *tree;
    int n;
    int cap;
} Fenwick;

BIT_FN void bit_init(Fenwick *f, int n) {
    if (n < 16) n = 16;
    f->n = n;
    f->cap = n + 1;
    f->tree = (long long *)calloc((size_t)f->cap, sizeof(long long));
}

BIT_FN void bit_reset(Fenwick *f, int n) {
    if (n + 1 > f->cap) {
        int new_cap = f->cap < 16 ? 16 : f->cap;
        while (new_cap < n + 1) new_cap *= 2;
        f->tree = (long long *)realloc(f->tree, (size_t)new_cap * sizeof(long long));
        f->cap = new_cap;
    }
    f->n = n;
    memset(f->tree, 0, (size_t)(n + 1) * sizeof(long long));
}

BIT_FN void bit_free_all(Fenwick *f) {
    free(f->tree);
    f->tree = NULL;
    f->n = 0;
    f->cap = 0;
}

BIT_FN void bit_add(Fenwick *f, int idx, long long delta) {
    for (; idx <= f->n; idx += idx & -idx) f->tree[idx] += delta;
}

/* Prefix sum [1..idx] */
BIT_FN long long bit_sum(const Fenwick *f, int idx) {
    long long s = 0;
    for (; idx > 0; idx -= idx & -idx) s += f->tree[idx];
    return s;
}

/* Range sum [l..r] */
BIT_FN long long bit_range(const Fenwick *f, int l, int r) {
    return l > r ? 0 : bit_sum(f, r) - bit_sum(f, l - 1);
}

/* Smallest 1-based index idx such that bit_sum(idx) >= target (requires non-negative values) */
BIT_FN int bit_lower_bound(const Fenwick *f, long long target) {
    int idx = 0;
    int step = 1;
    while ((step << 1) <= f->n) step <<= 1;
    for (; step > 0; step >>= 1) {
        if (idx + step <= f->n && f->tree[idx + step] < target) {
            idx += step;
            target -= f->tree[idx];
        }
    }
    return idx + 1;
}

#endif /* BIT_H */
