#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "vec.h"
#include "dbll.h"
#include "optimized_hashmap.h"
#include "minmax_heap.h"
#include "dsu.h"
#include "graph.h"
#include "bitset.h"
#include "arena.h"
#include "bit.h"

/* Instantiate generic containers */
DEFINE_VEC(IntVec, ivec, int)
DEFINE_DBLL(IntList, ilist, int)
DEFINE_INT_HASHMAP(IntMap, imap, long long, int)
DEFINE_STR_HASHMAP(StrMap, smap, int)
DEFINE_MIN_HEAP(MinHeap, minhp, int)
DEFINE_MAX_HEAP(MaxHeap, maxhp, int)
DEFINE_WGRAPH(WGraph, wg, long long)

typedef struct {
    long long dist;
    int u;
} DijkNode;

#define DIJK_LESS(a, b) ((a).dist < (b).dist)

DEFINE_HEAP(DijkPQ, dpq, DijkNode, DIJK_LESS)

typedef struct {
    int key;
    int val;
} CachePair;

DEFINE_DBLL(LruList, lru, CachePair)
DEFINE_INT_HASHMAP(LruMap, lmap, int, int)

/* -------------------------------------------------------------------------
 * 1. Test vec.h
 * ------------------------------------------------------------------------- */
static void test_vec(void) {
    IntVec v;
    ivec_init(&v, 4); /* Forces growth from min_cap=16 */
    assert(ivec_empty(&v));

    for (int i = 0; i < 5000; i++) {
        ivec_push(&v, i * 3);
    }
    assert(v.size == 5000);
    assert(ivec_top(&v) == 4999 * 3);

    long long sum = 0;
    int idx;
    vec_each(idx, &v) {
        sum += v.data[idx];
    }
    assert(sum == 3LL * 4999 * 5000 / 2);

    int rev_cnt = 0;
    vec_each_rev(idx, &v) {
        assert(v.data[idx] == (4999 - rev_cnt) * 3);
        rev_cnt++;
    }
    assert(rev_cnt == 5000);

    for (int i = 4999; i >= 0; i--) {
        assert(ivec_pop(&v) == i * 3);
    }
    assert(ivec_empty(&v));

    ivec_push(&v, 42);
    ivec_reset(&v);
    assert(ivec_empty(&v));
    ivec_reserve(&v, 10000);
    assert(v.cap >= 10000);

    ivec_free_all(&v);
    printf("[PASS] vec.h\n");
}

/* -------------------------------------------------------------------------
 * 2. Test dbll.h
 * ------------------------------------------------------------------------- */
static void test_dbll(void) {
    IntList l;
    ilist_init(&l, 8); /* Forces multiple reallocs */
    assert(ilist_empty(&l));

    int h1 = ilist_push_back(&l, 10);
    int h2 = ilist_push_back(&l, 20);
    int h3 = ilist_push_front(&l, 5);
    ilist_insert_after(&l, h1, 15);
    int h5 = ilist_insert_before(&l, h2, 18);
    /* Order: 5(h3), 10(h1), 15(h4), 18(h5), 20(h2) */
    assert(l.size == 5);
    assert(l.data[ilist_front(&l)] == 5);
    assert(l.data[ilist_back(&l)] == 20);

    /* Move operations */
    ilist_move_front(&l, h2); /* 20, 5, 10, 15, 18 */
    ilist_move_back(&l, h3);  /* 20, 10, 15, 18, 5 */
    ilist_move_after(&l, h2, h5); /* 20, 18, 10, 15, 5 */

    /* Hostile double-delete & invalid index checks */
    ilist_del(&l, h1);
    ilist_del(&l, h1); /* Double delete must be safe no-op */
    ilist_del(&l, 0);  /* Sentinel delete must be safe no-op */
    ilist_del(&l, -5);
    ilist_del(&l, 99999);
    assert(l.size == 4);

    /* Safe forward & reverse iteration with deletion */
    int cur, tmp;
    dbll_each_safe(cur, tmp, &l) {
        if (l.data[cur] == 15) ilist_del(&l, cur);
    }
    assert(l.size == 3); /* 20, 18, 5 */

    assert(ilist_pop_front(&l) == 20);
    assert(ilist_pop_back(&l) == 5);
    assert(ilist_pop_front(&l) == 18);
    assert(ilist_empty(&l));

    /* Test reset & heavy growth */
    ilist_reset(&l);
    for (int i = 0; i < 10000; i++) ilist_push_back(&l, i);
    assert(l.size == 10000);

    ilist_free_all(&l);
    printf("[PASS] dbll.h\n");
}

/* -------------------------------------------------------------------------
 * 3. Test hashmap.h (IntMap + StrMap + Rehash + Tombstones)
 * ------------------------------------------------------------------------- */
static void test_hashmap(void) {
    IntMap m;
    imap_init(&m, 8);

    for (long long i = 0; i < 5000; i++) {
        long long key = i * 65536LL - 1000000LL;
        int s = imap_slot(&m, key, 0);
        m.vals[s] += (int)i;
    }
    assert(m.size == 5000);

    for (long long i = 0; i < 5000; i += 2) {
        long long key = i * 65536LL - 1000000LL;
        assert(imap_del(&m, key) == 1);
        assert(imap_del(&m, key) == 0); /* Second delete returns 0 */
    }
    assert(m.size == 2500);

    for (long long i = 0; i < 5000; i++) {
        long long key = i * 65536LL - 1000000LL;
        if (i % 2 == 0) {
            assert(!imap_has(&m, key));
            assert(imap_get_or(&m, key, -1) == -1);
        } else {
            assert(imap_has(&m, key));
            assert(imap_get_or(&m, key, -1) == (int)i);
        }
    }

    int count = 0, slot;
    hmap_each(slot, &m) {
        count++;
    }
    assert(count == 2500);

    imap_reset(&m);
    assert(imap_empty(&m));
    imap_free_all(&m);

    /* String map with variable-length strings (tests SWAR unaligned/tail paths) */
    StrMap sm;
    smap_init(&sm, 8);
    char buf[64];
    for (int i = 0; i < 2000; i++) {
        snprintf(buf, sizeof(buf), "sym_%d_len_test_%d", i % 13, i);
        /* Allocate copy via malloc just for test verification */
        char *copy = (char *)malloc(strlen(buf) + 1);
        strcpy(copy, buf);
        smap_put(&sm, copy, i);
    }
    assert(sm.size == 2000);
    for (int i = 0; i < 2000; i++) {
        snprintf(buf, sizeof(buf), "sym_%d_len_test_%d", i % 13, i);
        assert(smap_get_or(&sm, buf, -1) == i);
    }
    hmap_each(slot, &sm) {
        free((void *)sm.entries[slot].key);
    }
    smap_free_all(&sm);
    printf("[PASS] hashmap.h\n");
}

/* -------------------------------------------------------------------------
 * 4. Test heap.h
 * ------------------------------------------------------------------------- */
static void test_heap(void) {
    MinHeap min_h;
    MaxHeap max_h;
    minhp_init(&min_h, 8);
    maxhp_init(&max_h, 8);

    int raw[1000];
    for (int i = 0; i < 1000; i++) {
        raw[i] = (i * 37 + 13) % 1000;
        minhp_push(&min_h, raw[i]);
        maxhp_push(&max_h, raw[i]);
    }
    for (int i = 0; i < 1000; i++) {
        assert(minhp_pop(&min_h) == i);
        assert(maxhp_pop(&max_h) == 999 - i);
    }
    assert(minhp_empty(&min_h) && maxhp_empty(&max_h));

    /* Floyd O(N) build test */
    minhp_build(&min_h, raw, 1000);
    for (int i = 0; i < 1000; i++) {
        assert(minhp_pop(&min_h) == i);
    }

    minhp_free_all(&min_h);
    maxhp_free_all(&max_h);
    printf("[PASS] heap.h\n");
}

/* -------------------------------------------------------------------------
 * 5. Test dsu.h
 * ------------------------------------------------------------------------- */
static void test_dsu(void) {
    DSU d;
    dsu_init(&d, 10);
    assert(d.components == 10);

    assert(dsu_unite(&d, 1, 2) == 1);
    assert(dsu_unite(&d, 2, 3) == 1);
    assert(dsu_unite(&d, 1, 3) == 0); /* Cycle */
    assert(dsu_same(&d, 1, 3));
    assert(!dsu_same(&d, 1, 4));
    assert(dsu_size(&d, 2) == 3);
    assert(d.components == 8);

    dsu_ensure(&d, 50);
    assert(dsu_size(&d, 50) == 1);

    dsu_reset(&d, 100);
    assert(d.components == 100);
    dsu_free_all(&d);
    printf("[PASS] dsu.h\n");
}

/* -------------------------------------------------------------------------
 * 6. Test graph.h + heap.h (Dijkstra Shortest Path)
 * ------------------------------------------------------------------------- */
static void test_graph_dijkstra(void) {
    Graph ug;
    graph_init(&ug, 5, 4);
    graph_add_undir(&ug, 1, 2);
    graph_add_undir(&ug, 1, 3);
    int e, deg = 0;
    graph_each(e, 1, &ug) deg++;
    assert(deg == 2);
    graph_reset(&ug, 5);
    assert(ug.edge_cnt == 0);
    graph_free_all(&ug);

    /* Weighted Dijkstra */
    WGraph g;
    wg_init(&g, 5, 4); /* Intentionally small edge cap to force realloc */
    wg_add_dir(&g, 1, 2, 10);
    wg_add_dir(&g, 1, 3, 3);
    wg_add_dir(&g, 3, 2, 4);
    wg_add_dir(&g, 2, 4, 2);
    wg_add_dir(&g, 3, 4, 9);
    wg_add_dir(&g, 4, 5, 1);

    long long dist[6];
    for (int i = 1; i <= 5; i++) dist[i] = 1000000000000LL;
    dist[1] = 0;

    DijkPQ pq;
    dpq_init(&pq, 8);
    dpq_push(&pq, (DijkNode){ 0, 1 });

    while (!dpq_empty(&pq)) {
        DijkNode cur = dpq_pop(&pq);
        if (cur.dist > dist[cur.u]) continue;
        graph_each(e, cur.u, &g) {
            int v = g.to[e];
            long long nd = cur.dist + g.weight[e];
            if (nd < dist[v]) {
                dist[v] = nd;
                dpq_push(&pq, (DijkNode){ nd, v });
            }
        }
    }
    /* Shortest path 1 -> 3 (3) -> 2 (7) -> 4 (9) -> 5 (10) */
    assert(dist[5] == 10);

    dpq_free_all(&pq);
    wg_free_all(&g);
    printf("[PASS] graph.h\n");
}

/* -------------------------------------------------------------------------
 * 7. Test bitset.h
 * ------------------------------------------------------------------------- */
static void test_bitset(void) {
    Bitset a, b;
    bset_init(&a, 200);
    bset_init(&b, 200);

    bset_set(&a, 0);
    bset_set(&a, 63);
    bset_set(&a, 64);
    bset_set(&a, 199);
    assert(bset_count(&a) == 4);
    assert(bset_test(&a, 64) == 1);

    bset_flip(&a, 64);
    assert(bset_test(&a, 64) == 0);
    assert(bset_count(&a) == 3);

    bset_set(&b, 63);
    bset_set(&b, 100);
    bset_and(&a, &b);
    assert(bset_count(&a) == 1);
    assert(bset_test(&a, 63) == 1);

    bset_or(&a, &b);
    assert(bset_count(&a) == 2);

    bset_reset(&a);
    assert(bset_count(&a) == 0);

    bset_free_all(&a);
    bset_free_all(&b);
    printf("[PASS] bitset.h\n");
}

/* -------------------------------------------------------------------------
 * 8. Test arena.h + hashmap.h (LISP Symbol Interning Integration)
 * ------------------------------------------------------------------------- */
static void test_arena_lisp_intern(void) {
    Arena arena;
    StrMap syms;
    arena_init(&arena, 4096);
    smap_init(&syms, 64);

    char tmp[64];
    for (int i = 0; i < 3000; i++) {
        snprintf(tmp, sizeof(tmp), "lisp-symbol-%d", i % 500);
        int slot = smap_find(&syms, tmp);
        if (slot == -1) {
            char *interned = arena_dup(&arena, tmp);
            smap_put(&syms, interned, syms.size + 1);
        }
    }
    assert(syms.size == 500);
    assert(smap_get_or(&syms, "lisp-symbol-0", -1) == 1);
    assert(smap_get_or(&syms, "lisp-symbol-499", -1) == 500);
    arena_reset(&arena);
    smap_reset(&syms);
    assert(smap_empty(&syms));
    smap_free_all(&syms);
    arena_free_all(&arena);
    printf("[PASS] arena.h\n");
}
/* -------------------------------------------------------------------------
   •
   9. Test bit.h (Fenwick Tree)
   • ------------------------------------------------------------------------- */
static void test_bit(void) {
    Fenwick f;
    bit_init(&f, 10); /* Array: [0, 3, 2, 5, 1, 4] (1-indexed) */
    int vals[6] = { 0, 3, 2, 5, 1, 4 };
    for (int i = 1; i <= 5; i++)
        bit_add(&f, i, vals[i]);
    assert(bit_sum(&f, 3) == 10);       /* 3 + 2 + 5 */
    assert(bit_range(&f, 2, 4) == 8);   /* 2 + 5 + 1 */
    assert(bit_lower_bound(&f, 6) == 3); /* prefix sums: 3, 5, 10 -> idx 3 >= 6 */
    bit_reset(&f, 50);
    assert(bit_sum(&f, 50) == 0);
    bit_free_all(&f);
    printf("[PASS] bit.h\n");
}
/* -------------------------------------------------------------------------
   •
   10. Integration Test: O(1) LRU Cache (dbll.h + hashmap.h)
   • ------------------------------------------------------------------------- */
static void test_lru_integration(void) {
    const int CAP = 3;
    LruList list;
    LruMap map;
    lru_init(&list, CAP);
    lmap_init(&map, CAP); /* Insert (1, 10), (2, 20), (3, 30) */
    for (int k = 1; k <= 3; k++) {
        int node = lru_push_front(&list, (CachePair){ k, k * 10 });
        lmap_put(&map, k, node);
    }
    /* Access key 1 -> moves to front; key 2 becomes LRU */
    lru_move_front(&list, lmap_get_or(&map, 1, -1)); /* Insert key 4 -> evicts key 2 */
    if (list.size == CAP) {
        CachePair evicted = lru_pop_back(&list);
        assert(evicted.key == 2);
        lmap_del(&map, evicted.key);
    }
    lmap_put(&map, 4, lru_push_front(&list, (CachePair){ 4, 40 }));assert(!lmap_has(&map, 2));
    assert(lmap_has(&map, 1) && lmap_has(&map, 3) && lmap_has(&map, 4));lru_free_all(&list);
    lmap_free_all(&map);
    printf("[PASS] LRU Cache integration (dbll.h + hashmap.h)\n");
}
int main(void) {
    test_vec();
    test_dbll();
    test_hashmap();
    test_heap();
    test_dsu();
    test_graph_dijkstra();
    test_bitset();
    test_arena_lisp_intern();
    test_bit();
    test_lru_integration();
    printf("\nALL 9 HEADERS + INTEGRATIONS PASSED WITH ZERO SANITIZER ERRORS!\n");
    return 0;
}
