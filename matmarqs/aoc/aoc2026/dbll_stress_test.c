#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "dbll.h"

typedef struct {
    long long key;
    int tag;
} Payload;

DEFINE_DBLL(TestList, tl, Payload)

/* Fast deterministic PRNG (xorshift64) */
static unsigned long long rng_state = 0x123456789ABCDEF0ULL;
static unsigned long long rng_next(void) {
    unsigned long long x = rng_state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    return rng_state = x;
}
static int rng_int(int n) {
    return (int)(rng_next() % (unsigned long long)n);
}

/* Brute-force oracle storing active node indices in order */
#define MAX_REF 300000
static int ref_order[MAX_REF];
static int ref_size = 0;
static int ref_alive[MAX_REF];

static void ref_insert(int pos_in_array, int idx) {
    memmove(&ref_order[pos_in_array + 1], &ref_order[pos_in_array],
            (size_t)(ref_size - pos_in_array) * sizeof(int));
    ref_order[pos_in_array] = idx;
    ref_size++;
    ref_alive[idx] = 1;
}

static void ref_erase_at(int pos_in_array) {
    int idx = ref_order[pos_in_array];
    ref_alive[idx] = 0;
    memmove(&ref_order[pos_in_array], &ref_order[pos_in_array + 1],
            (size_t)(ref_size - pos_in_array - 1) * sizeof(int));
    ref_size--;
}

static int ref_find_pos(int idx) {
    for (int i = 0; i < ref_size; i++) {
        if (ref_order[i] == idx) return i;
    }
    return -1;
}

/* Full structural invariant & oracle comparison check */
static void verify_all(const TestList *l) {
    assert(l->size == ref_size);
    assert(tl_empty(l) == (ref_size == 0));

    if (ref_size == 0) {
        assert(l->next[0] == 0);
        assert(l->prev[0] == 0);
    } else {
        assert(tl_front(l) == ref_order[0]);
        assert(tl_back(l) == ref_order[ref_size - 1]);
    }

    /* 1. Verify forward links match oracle 1-to-1 */
    int count = 0;
    int idx;
    dbll_each(idx, l) {
        assert(count < ref_size);
        assert(idx == ref_order[count]);
        assert(l->prev[idx] >= 0);
        assert(l->data[idx].key == (long long)idx * 1000003LL + l->data[idx].tag);
        count++;
    }
    assert(count == ref_size);

    /* 2. Verify reverse links match oracle 1-to-1 */
    count = ref_size - 1;
    dbll_each_rev(idx, l) {
        assert(count >= 0);
        assert(idx == ref_order[count]);
        count--;
    }
    assert(count == -1);

    /* 3. Verify free-list has no cycles and exact count = (used - 1 - size) */
    int free_count = 0;
    int f = l->free_head;
    int max_free = l->used;
    while (f != 0) {
        assert(f > 0 && f < l->used);
        assert(l->prev[f] == -1);
        assert(!ref_alive[f]);
        free_count++;
        assert(free_count <= max_free); /* Cycle detector */
        f = l->next[f];
    }
    assert(free_count + l->size == l->used - 1);
}

static Payload make_payload(int expected_idx_hint, int tag) {
    /* Will be patched with exact idx right after insertion */
    Payload p = { (long long)expected_idx_hint, tag };
    return p;
}

int main(void) {
    printf("=== PHASE 1: Merciless Differential Fuzzing (500,000 ops) ===\n");
    TestList l;
    /* Start intentionally tiny (cap=16) to force many realloc expansions */
    tl_init(&l, 16);
    memset(ref_alive, 0, sizeof(ref_alive));
    ref_size = 0;

    int next_tag = 1;
    const int TOTAL_OPS = 500000;

    for (int step = 1; step <= TOTAL_OPS; step++) {
        /* Periodically test bulk growth and reset */
        if (step % 75000 == 0) {
            tl_reset(&l);
            memset(ref_alive, 0, sizeof(ref_alive));
            ref_size = 0;
            verify_all(&l);
            continue;
        }

        /* Bias toward growth during first half of each epoch, churn during second half */
        int epoch_pos = step % 75000;
        int op = rng_int(100);

        if (epoch_pos < 35000 && op < 55 && ref_size < MAX_REF - 5) {
            /* Insertion burst to force multiple reallocs */
            int mode = rng_int(4);
            int tag = next_tag++;
            int idx;
            if (mode == 0 || ref_size == 0) {
                idx = tl_push_back(&l, make_payload(0, tag));
                l.data[idx].key = (long long)idx * 1000003LL + tag;
                ref_insert(ref_size, idx);
            } else if (mode == 1) {
                idx = tl_push_front(&l, make_payload(0, tag));
                l.data[idx].key = (long long)idx * 1000003LL + tag;
                ref_insert(0, idx);
            } else if (mode == 2) {
                int rpos = rng_int(ref_size);
                int target = ref_order[rpos];
                idx = tl_insert_after(&l, target, make_payload(0, tag));
                l.data[idx].key = (long long)idx * 1000003LL + tag;
                ref_insert(rpos + 1, idx);
            } else {
                int rpos = rng_int(ref_size);
                int target = ref_order[rpos];
                idx = tl_insert_before(&l, target, make_payload(0, tag));
                l.data[idx].key = (long long)idx * 1000003LL + tag;
                ref_insert(rpos, idx);
            }
        } else if (op < 75 && ref_size > 0) {
            /* Deletion & Pop */
            int mode = rng_int(3);
            if (mode == 0) {
                int front_idx = tl_front(&l);
                Payload p = tl_pop_front(&l);
                assert(p.key == (long long)front_idx * 1000003LL + p.tag);
                ref_erase_at(0);
            } else if (mode == 1) {
                int back_idx = tl_back(&l);
                Payload p = tl_pop_back(&l);
                assert(p.key == (long long)back_idx * 1000003LL + p.tag);
                ref_erase_at(ref_size - 1);
            } else {
                int rpos = rng_int(ref_size);
                int target = ref_order[rpos];
                tl_del(&l, target);
                ref_erase_at(rpos);
            }
        } else if (op < 92 && ref_size > 0) {
            /* In-place relinking (move_front, move_back, move_after) */
            int rpos = rng_int(ref_size);
            int idx = ref_order[rpos];
            int mode = rng_int(3);
            if (mode == 0) {
                tl_move_front(&l, idx);
                ref_erase_at(rpos);
                ref_insert(0, idx);
            } else if (mode == 1) {
                tl_move_back(&l, idx);
                ref_erase_at(rpos);
                ref_insert(ref_size, idx);
            } else {
                int ppos = rng_int(ref_size);
                int pos_idx = ref_order[ppos];
                tl_move_after(&l, pos_idx, idx);
                if (idx != pos_idx && l.next[pos_idx] == idx) {
                    ref_erase_at(rpos);
                    int new_ppos = ref_find_pos(pos_idx);
                    ref_insert(new_ppos + 1, idx);
                }
            }
        } else if (op < 97) {
            /* Hostile fuzzing: try deleting/moving stale, sentinel, or out-of-range indices */
            int bad_idx = rng_int(l.used + 50) - 25;
            if (bad_idx <= 0 || bad_idx >= l.used || !ref_alive[bad_idx]) {
                tl_del(&l, bad_idx);
                tl_move_front(&l, bad_idx);
                tl_move_back(&l, bad_idx);
            }
        } else if (ref_size > 10) {
            /* Safe traversal filter: delete every element with tag % 7 == 0 */
            int cur, tmp;
            if (rng_int(2) == 0) {
                dbll_each_safe(cur, tmp, &l) {
                    if (l.data[cur].tag % 7 == 0) {
                        int p = ref_find_pos(cur);
                        ref_erase_at(p);
                        tl_del(&l, cur);
                    }
                }
            } else {
                dbll_each_rev_safe(cur, tmp, &l) {
                    if (l.data[cur].tag % 7 == 0) {
                        int p = ref_find_pos(cur);
                        ref_erase_at(p);
                        tl_del(&l, cur);
                    }
                }
            }
        }

        /* Full O(N) structural verification every 250 steps */
        if (step % 250 == 0) {
            verify_all(&l);
        }
    }
    verify_all(&l);
    printf("PASSED: 500,000 randomized fuzz operations (peak cap=%d, max used=%d)\n", l.cap, l.used);
    tl_free_all(&l);

    printf("\n=== PHASE 2: Raw Speed Benchmark (10,000,000 ops) ===\n");
    const int N = 2000000;
    TestList bench;
    tl_init(&bench, N);

    clock_t t0 = clock();
    int *handles = (int *)malloc((size_t)N * sizeof(int));

    /* 1. 2,000,000 push_back */
    for (int i = 0; i < N; i++) {
        handles[i] = tl_push_back(&bench, (Payload){ i, i });
    }
    /* 2. 2,000,000 move_front */
    for (int i = 0; i < N; i += 2) {
        tl_move_front(&bench, handles[i]);
    }
    /* 3. 1,000,000 arbitrary deletions */
    for (int i = 1; i < N; i += 2) {
        tl_del(&bench, handles[i]);
    }
    /* 4. 1,000,000 slab-recycled insertions */
    for (int i = 1; i < N; i += 2) {
        handles[i] = tl_push_front(&bench, (Payload){ i * 2, i });
    }
    /* 5. Full scan of 2,000,000 nodes */
    long long checksum = 0;
    int cur;
    dbll_each(cur, &bench) {
        checksum += bench.data[cur].key;
    }
    /* 6. Pop all 2,000,000 nodes */
    while (!tl_empty(&bench)) {
        tl_pop_front(&bench);
    }

    clock_t t1 = clock();
    double elapsed = (double)(t1 - t0) / CLOCKS_PER_SEC;
    printf("Completed 10,000,000 list ops in %.4f seconds (checksum=%lld)\n", elapsed, checksum);

    free(handles);
    tl_free_all(&bench);
    return 0;
}
