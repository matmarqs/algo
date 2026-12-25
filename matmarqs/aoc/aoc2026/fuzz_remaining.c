#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "minmax_heap.h"
#include "dsu.h"
#include "bit.h"
#include "bitset.h"
#include "graph.h"
#include "optimized_hashmap.h"
#include "arena.h"

/* Deterministic xorshift64 PRNG */
static uint64_t rng_state = 0x9E3779B97F4A7C15ULL;
static uint64_t rng_next(void) {
    uint64_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    return rng_state = x;
}
static int rng_int(int n) {
    return (int)(rng_next() % (uint64_t)n);
}

/* =========================================================================
 * 1. Differential Fuzzing: heap.h (100,000 random push/pop/build vs sorted oracle)
 * ========================================================================= */
typedef struct {
    int priority;
    int id;
} Job;
#define JOB_LESS(a, b) ((a).priority != (b).priority ? (a).priority < (b).priority : (a).id < (b).id)
DEFINE_HEAP(JobHeap, jhp, Job, JOB_LESS)

    static int cmp_job(const void *a, const void *b) {
    const Job *ja = (const Job *)a;
    const Job *jb = (const Job *)b;
    if (ja->priority != jb->priority) return (ja->priority > jb->priority) - (ja->priority < jb->priority);
    return (ja->id > jb->id) - (ja->id < jb->id);
}

static void fuzz_heap(void) {
    JobHeap h;
    jhp_init(&h, 4);

    Job oracle[5000];
    int o_sz = 0;

    for (int step = 1; step <= 100000; step++) {
        if (step % 15000 == 0) {
            /* Test O(N) Floyd build from random array */
            int n = rng_int(1500) + 1;
            for (int i = 0; i < n; i++) {
                oracle[i] = (Job){ rng_int(500) - 250, i };
            }
            o_sz = n;
            jhp_build(&h, oracle, n);
            qsort(oracle, (size_t)o_sz, sizeof(Job), cmp_job);
            assert(h.size == o_sz);
            assert(jhp_top(&h).priority == oracle[0].priority && jhp_top(&h).id == oracle[0].id);
            continue;
        }

        int op = rng_int(100);
        if ((op < 55 && o_sz < 4900) || o_sz == 0) {
            Job x = { rng_int(1000) - 500, step };
            jhp_push(&h, x);
            oracle[o_sz++] = x;
            qsort(oracle, (size_t)o_sz, sizeof(Job), cmp_job);
        } else {
            Job got = jhp_pop(&h);
            Job exp = oracle[0];
            assert(got.priority == exp.priority && got.id == exp.id);
            memmove(&oracle[0], &oracle[1], (size_t)(o_sz - 1) * sizeof(Job));
            o_sz--;
        }

        assert(h.size == o_sz);
        assert(jhp_empty(&h) == (o_sz == 0));
        if (o_sz > 0) {
            Job top = jhp_top(&h);
            assert(top.priority == oracle[0].priority && top.id == oracle[0].id);
        }
    }

    jhp_free_all(&h);
    jhp_free_all(&h); /* Double-free idempotency check */
    printf("[FUZZ PASS] heap.h (100,000 random ops + Floyd build)\n");
}

/* =========================================================================
 * 2. Differential Fuzzing: dsu.h (100,000 random unite/same/size vs BFS oracle)
 * ========================================================================= */
static void fuzz_dsu(void) {
    const int N = 200;
    DSU d;
    dsu_init(&d, 0); /* Edge case: init with 0 */
    dsu_reset(&d, N);

    int adj[200][200];
    memset(adj, 0, sizeof(adj));
    int expected_comps = N;

    for (int step = 1; step <= 100000; step++) {
        if (step % 12000 == 0) {
            dsu_reset(&d, N);
            memset(adj, 0, sizeof(adj));
            expected_comps = N;
            assert(d.components == expected_comps);
            continue;
        }

        int u = rng_int(N) + 1; /* 1-indexed */
        int v = rng_int(N) + 1;

        /* BFS on oracle graph to find true connectivity & component size */
        int vis[201] = {0};
        int q[201], qh = 0, qt = 0;
        q[qt++] = u;
        vis[u] = 1;
        while (qh < qt) {
            int cur = q[qh++];
            for (int nxt = 1; nxt <= N; nxt++) {
                if (adj[cur - 1][nxt - 1] && !vis[nxt]) {
                    vis[nxt] = 1;
                    q[qt++] = nxt;
                }
            }
        }

        assert(dsu_same(&d, u, v) == vis[v]);
        assert(dsu_size(&d, u) == qt);

        if (rng_int(100) < 35) {
            int merged = dsu_unite(&d, u, v);
            assert(merged == !vis[v]);
            if (!vis[v]) {
                adj[u - 1][v - 1] = adj[v - 1][u - 1] = 1;
                expected_comps--;
            }
            assert(d.components == expected_comps);
        }
    }

    dsu_free_all(&d);
    dsu_free_all(&d); /* Double-free idempotency */
    printf("[FUZZ PASS] dsu.h (100,000 random ops vs BFS connectivity oracle)\n");
}

/* =========================================================================
 * 3. Differential Fuzzing: bit.h (100,000 random add/range/lower_bound vs array)
 * ========================================================================= */
static void fuzz_bit(void) {
    const int N = 500;
    Fenwick f;
    bit_init(&f, 0); /* Edge case: init with 0 */
    bit_reset(&f, N);

    long long arr[501];
    memset(arr, 0, sizeof(arr));

    for (int step = 1; step <= 100000; step++) {
        if (step % 20000 == 0) {
            bit_reset(&f, N);
            memset(arr, 0, sizeof(arr));
        }

        int op = rng_int(3);
        if (op == 0) {
            /* Point add (non-negative so lower_bound remains valid) */
            int idx = rng_int(N) + 1;
            long long delta = rng_int(50);
            bit_add(&f, idx, delta);
            arr[idx] += delta;
        } else if (op == 1) {
            /* Range sum [l..r] */
            int l = rng_int(N) + 1;
            int r = rng_int(N) + 1;
            if (l > r) { int t = l; l = r; r = t; }
            long long exp = 0;
            for (int i = l; i <= r; i++) exp += arr[i];
            assert(bit_range(&f, l, r) == exp);
        } else {
            /* lower_bound */
            long long total = 0;
            for (int i = 1; i <= N; i++) total += arr[i];
            long long target = total == 0 ? 1 : (rng_int((int)total) + 1);
            int got = bit_lower_bound(&f, target);
            long long pref = 0;
            int exp = N + 1;
            for (int i = 1; i <= N; i++) {
                pref += arr[i];
                if (pref >= target) {
                    exp = i;
                    break;
                }
            }
            assert(got == exp);
        }
    }

    bit_free_all(&f);
    bit_free_all(&f);
    printf("[FUZZ PASS] bit.h (100,000 random add/range/lower_bound ops)\n");
}

/* =========================================================================
 * 4. Differential Fuzzing: bitset.h (50,000 random bit ops vs byte array)
 * ========================================================================= */
static void fuzz_bitset(void) {
    const int BITS = 517; /* Non-multiple of 64 to stress boundary words */
    Bitset a, b;
    bset_init(&a, BITS);
    bset_init(&b, BITS);

    unsigned char ref_a[517] = {0};
    unsigned char ref_b[517] = {0};

    for (int step = 1; step <= 50000; step++) {
        int op = rng_int(6);
        int idx = rng_int(BITS);

        if (op == 0) {
            bset_set(&a, idx);
            ref_a[idx] = 1;
        } else if (op == 1) {
            bset_clear(&a, idx);
            ref_a[idx] = 0;
        } else if (op == 2) {
            bset_flip(&a, idx);
            ref_a[idx] ^= 1;
        } else if (op == 3) {
            bset_set(&b, idx);
            ref_b[idx] = 1;
        } else if (op == 4) {
            bset_or(&a, &b);
            for (int i = 0; i < BITS; i++) ref_a[i] |= ref_b[i];
        } else {
            bset_and(&a, &b);
            for (int i = 0; i < BITS; i++) ref_a[i] &= ref_b[i];
        }

        if (step % 250 == 0) {
            int cnt = 0;
            for (int i = 0; i < BITS; i++) {
                assert(bset_test(&a, i) == ref_a[i]);
                cnt += ref_a[i];
            }
            assert(bset_count(&a) == cnt);
        }
    }

    bset_free_all(&a);
    bset_free_all(&b);
    printf("[FUZZ PASS] bitset.h (50,000 random bitwise & popcount ops)\n");
}

/* =========================================================================
 * 5. Heavy Tombstone Churn: DEFINE_STR_HASHMAP + Arena (200,000 ops, constant size)
 * ========================================================================= */
DEFINE_STR_HASHMAP(StrFuzzMap, sfmap, int)

    static void fuzz_strmap_tombstones(void) {
    Arena arena;
    StrFuzzMap m;
    arena_init(&arena, 8192);
    sfmap_init(&m, 16);

    /* Pre-generate 1,000 strings of varying lengths (0 to 35 bytes) */
    const char *pool[1000];
    int alive[1000] = {0};
    int val_ref[1000] = {0};
    int active_count = 0;

    char buf[64], tmp[64];
    for (int i = 0; i < 1000; i++) {
        int len = i % 36;
        for (int j = 0; j < len; j++) tmp[j] = (char)('a' + ((i + j) % 26));
        tmp[len] = '\0';
        if (len >= 5) {
            snprintf(buf, sizeof(buf), "%04d_%.*s", i, len - 5, tmp + 5);
        } else {
            snprintf(buf, sizeof(buf), "k%d", i);
        }
        pool[i] = arena_dup(&arena, buf);
    }

    /* Repeatedly insert and delete while keeping size <= 200 to saturate tombstones */
    for (int step = 1; step <= 200000; step++) {
        int id = rng_int(1000);
        if (!alive[id] && active_count < 200) {
            int v = step;
            sfmap_put(&m, pool[id], v);
            alive[id] = 1;
            val_ref[id] = v;
            active_count++;
        } else if (alive[id]) {
            assert(sfmap_get_or(&m, pool[id], -1) == val_ref[id]);
            assert(sfmap_del(&m, pool[id]) == 1);
            assert(!sfmap_has(&m, pool[id]));
            alive[id] = 0;
            active_count--;
        }
        assert(m.size == active_count);
    }

    for (int i = 0; i < 1000; i++) {
        if (alive[i]) assert(sfmap_get_or(&m, pool[i], -1) == val_ref[i]);
        else assert(!sfmap_has(&m, pool[i]));
    }
    sfmap_free_all(&m);
    arena_free_all(&arena);
    printf("[FUZZ PASS] hashmap.h StrMap (200,000 heavy tombstone-churn ops)\n");
}
int main(void) {
    fuzz_heap();
    fuzz_dsu();
    fuzz_bit();
    fuzz_bitset();
    fuzz_strmap_tombstones();
    printf("\nALL DIFFERENTIAL FUZZ SUITES PASSED WITH ZERO ERRORS!\n");
    return 0;
}
