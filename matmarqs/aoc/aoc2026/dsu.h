#ifndef DSU_H
#define DSU_H

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#define DSU_FN static inline __attribute__((unused))
#else
#define DSU_FN static inline
#endif

typedef struct {
    int *e;         /* e[x] < 0: root with component size -e[x]; e[x] >= 0: parent */
    int n;          /* max elements (supports indices 0..n) */
    int cap;        /* allocated capacity */
    int components; /* active connected components count */
} DSU;

DSU_FN void dsu_init(DSU *d, int n) {
    if (n < 0) n = 0;
    int cap = n + 1 < 16 ? 16 : n + 1;
    d->n = n;
    d->cap = cap;
    d->components = n;
    d->e = (int *)malloc((size_t)cap * sizeof(int));
    memset(d->e, -1, (size_t)cap * sizeof(int));
}

DSU_FN void dsu_reset(DSU *d, int n) {
    if (n + 1 > d->cap) {
        int new_cap = d->cap < 16 ? 16 : d->cap;
        while (new_cap < n + 1) new_cap *= 2;
        d->e = (int *)realloc(d->e, (size_t)new_cap * sizeof(int));
        d->cap = new_cap;
    }
    d->n = n;
    d->components = n;
    memset(d->e, -1, (size_t)(n + 1) * sizeof(int));
}

DSU_FN void dsu_free_all(DSU *d) {
    free(d->e);
    d->e = NULL;
    d->n = 0;
    d->cap = 0;
    d->components = 0;
}

/* Auto-grows if index 'x' exceeds current 'n' (keeps dynamic convenience) */
DSU_FN void dsu_ensure(DSU *d, int x) {
    if (x < d->cap) {
        if (x > d->n) {
            d->components += (x - d->n);
            d->n = x;
        }
        return;
    }
    int old_cap = d->cap;
    int new_cap = old_cap < 16 ? 16 : old_cap;
    while (new_cap <= x) new_cap *= 2;
    d->e = (int *)realloc(d->e, (size_t)new_cap * sizeof(int));
    memset(d->e + old_cap, -1, (size_t)(new_cap - old_cap) * sizeof(int));
    d->cap = new_cap;
    if (x > d->n) {
        d->components += (x - d->n);
        d->n = x;
    }
}

/* Iterative path-halving find in O(alpha(N)) */
DSU_FN int dsu_find(DSU *d, int x) {
    int root = x;
    while (d->e[root] >= 0) {
        root = d->e[root];
    }
    while (d->e[x] >= 0) {
        int nxt = d->e[x];
        d->e[x] = root;
        x = nxt;
    }
    return root;
}

DSU_FN int dsu_same(DSU *d, int a, int b) {
    return dsu_find(d, a) == dsu_find(d, b);
}

/* Returns exact size of the connected component containing 'x' */
DSU_FN int dsu_size(DSU *d, int x) {
    return -d->e[dsu_find(d, x)];
}

/* Union by size: returns 1 if merged, 0 if already in the same set */
DSU_FN int dsu_unite(DSU *d, int a, int b) {
    a = dsu_find(d, a);
    b = dsu_find(d, b);
    if (a == b) return 0;
    if (d->e[a] > d->e[b]) { /* Note: sizes are negative, so > means smaller */
        int tmp = a;
        a = b;
        b = tmp;
    }
    d->e[a] += d->e[b];
    d->e[b] = a;
    d->components--;
    return 1;
}

#endif /* DSU_H */
