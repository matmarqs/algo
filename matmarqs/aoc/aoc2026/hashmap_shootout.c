#define _POSIX_C_SOURCE 199309L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* 1. Your hashmap.h */
#include "optimized_hashmap.h"
DEFINE_INT_HASHMAP(MyMap, mymap, int64_t, int64_t)

/* 2. klib's khash.h (famous for speed in bioinformatics & C) */
#include "khash.h"
KHASH_MAP_INIT_INT64(kh64, int64_t)

/* 3. Sean Barrett's stb_ds.h */
#define STB_DS_IMPLEMENTATION
#include "stb_ds.h"

/* 4. Troy Hanson's uthash.h (most widely used intrusive C hash table) */
#include "uthash.h"
typedef struct {
    int64_t key;
    int64_t val;
    UT_hash_handle hh;
} UtEntry;

/* High-resolution monotonic timer in milliseconds */
static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

/* Deterministic PRNG */
static uint64_t rng_state = 0x9E3779B97F4A7C15ULL;
static uint64_t rng_next(void) {
    uint64_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    return rng_state = x;
}

#define N 2000000

int main(void) {
    int64_t *keys = (int64_t *)malloc((size_t)N * sizeof(int64_t));
    int64_t *miss_keys = (int64_t *)malloc((size_t)N * sizeof(int64_t));
    for (int i = 0; i < N; i++) {
        keys[i] = (int64_t)rng_next();
        miss_keys[i] = (int64_t)rng_next();
    }

    printf("Benchmarking N = %d 64-bit keys (-O3 -march=native)\n\n", N);
    printf("%-14s | %9s | %9s | %9s | %9s | %9s\n",
           "Library", "Insert", "Hit", "Miss", "Del+Ins", "TOTAL");
    printf("---------------+-----------+-----------+-----------+-----------+----------\n");

    volatile int64_t sink = 0; /* Prevent dead-code elimination */

    /* =====================================================================
     * 1. YOUR hashmap.h
     * ===================================================================== */
    {
        MyMap m;
        mymap_init(&m, 16); /* Start small to include real resize costs */

        double t0 = now_ms();
        for (int i = 0; i < N; i++) mymap_put(&m, keys[i], i);
        double t1 = now_ms();

        int64_t sum = 0;
        for (int i = 0; i < N; i++) sum += mymap_get_or(&m, keys[i], 0);
        double t2 = now_ms();

        for (int i = 0; i < N; i++) sum += mymap_get_or(&m, miss_keys[i], 0);
        double t3 = now_ms();

        for (int i = 0; i < N; i += 2) mymap_del(&m, keys[i]);
        for (int i = 0; i < N; i += 2) mymap_put(&m, keys[i], i * 2);
        double t4 = now_ms();

        sink ^= sum;
        mymap_free_all(&m);

        printf("%-14s | %6.2f ms | %6.2f ms | %6.2f ms | %6.2f ms | %6.2f ms\n",
               "hashmap.h", t1 - t0, t2 - t1, t3 - t2, t4 - t3, t4 - t0);
    }

    /* =====================================================================
     * 2. klib khash.h
     * ===================================================================== */
    {
        khash_t(kh64) *h = kh_init(kh64);
        int absent;

        double t0 = now_ms();
        for (int i = 0; i < N; i++) {
            khint_t k = kh_put(kh64, h, keys[i], &absent);
            kh_val(h, k) = i;
        }
        double t1 = now_ms();

        int64_t sum = 0;
        for (int i = 0; i < N; i++) {
            khint_t k = kh_get(kh64, h, keys[i]);
            if (k != kh_end(h)) sum += kh_val(h, k);
        }
        double t2 = now_ms();

        for (int i = 0; i < N; i++) {
            khint_t k = kh_get(kh64, h, miss_keys[i]);
            if (k != kh_end(h)) sum += kh_val(h, k);
        }
        double t3 = now_ms();

        for (int i = 0; i < N; i += 2) {
            khint_t k = kh_get(kh64, h, keys[i]);
            if (k != kh_end(h)) kh_del(kh64, h, k);
        }
        for (int i = 0; i < N; i += 2) {
            khint_t k = kh_put(kh64, h, keys[i], &absent);
            kh_val(h, k) = i * 2;
        }
        double t4 = now_ms();

        sink ^= sum;
        kh_destroy(kh64, h);

        printf("%-14s | %6.2f ms | %6.2f ms | %6.2f ms | %6.2f ms | %6.2f ms\n",
               "khash.h", t1 - t0, t2 - t1, t3 - t2, t4 - t3, t4 - t0);
    }

    /* =====================================================================
     * 3. stb_ds.h
     * ===================================================================== */
    {
        struct { int64_t key; int64_t value; } *tbl = NULL;

        double t0 = now_ms();
        for (int i = 0; i < N; i++) hmput(tbl, keys[i], i);
        double t1 = now_ms();

        int64_t sum = 0;
        for (int i = 0; i < N; i++) sum += hmget(tbl, keys[i]);
        double t2 = now_ms();

        for (int i = 0; i < N; i++) sum += hmget(tbl, miss_keys[i]);
        double t3 = now_ms();

        for (int i = 0; i < N; i += 2) (void)hmdel(tbl, keys[i]);
        for (int i = 0; i < N; i += 2) hmput(tbl, keys[i], i * 2);
        double t4 = now_ms();

        sink ^= sum;
        hmfree(tbl);

        printf("%-14s | %6.2f ms | %6.2f ms | %6.2f ms | %6.2f ms | %6.2f ms\n",
               "stb_ds.h", t1 - t0, t2 - t1, t3 - t2, t4 - t3, t4 - t0);
    }

    /* =====================================================================
     * 4. uthash.h (uses slab pool so malloc doesn't unfairly handicap it)
     * ===================================================================== */
    {
        UtEntry *head = NULL;
        UtEntry *pool = (UtEntry *)malloc((size_t)(N + N / 2) * sizeof(UtEntry));
        int pool_ptr = 0;

        double t0 = now_ms();
        for (int i = 0; i < N; i++) {
            UtEntry *e = &pool[pool_ptr++];
            e->key = keys[i];
            e->val = i;
            HASH_ADD(hh, head, key, sizeof(int64_t), e);
        }
        double t1 = now_ms();

        int64_t sum = 0;
        for (int i = 0; i < N; i++) {
            UtEntry *e = NULL;
            HASH_FIND(hh, head, &keys[i], sizeof(int64_t), e);
            if (e) sum += e->val;
        }
        double t2 = now_ms();

        for (int i = 0; i < N; i++) {
            UtEntry *e = NULL;
            HASH_FIND(hh, head, &miss_keys[i], sizeof(int64_t), e);
            if (e) sum += e->val;
        }
        double t3 = now_ms();

        for (int i = 0; i < N; i += 2) {
            UtEntry *e = NULL;
            HASH_FIND(hh, head, &keys[i], sizeof(int64_t), e);
            if (e) HASH_DEL(head, e);
        }
        for (int i = 0; i < N; i += 2) {
            UtEntry *e = &pool[pool_ptr++];
            e->key = keys[i];
            e->val = i * 2;
            HASH_ADD(hh, head, key, sizeof(int64_t), e);
        }
        double t4 = now_ms();

        sink ^= sum;
        HASH_CLEAR(hh, head);
        free(pool);

        printf("%-14s | %6.2f ms | %6.2f ms | %6.2f ms | %6.2f ms | %6.2f ms\n",
               "uthash.h", t1 - t0, t2 - t1, t3 - t2, t4 - t3, t4 - t0);
    }

    /* =====================================================================
     * 5. ADVERSARIAL ANTI-HASH TEST (100,000 Codeforces Killer Keys)
     * ===================================================================== */
    printf("\n=== Adversarial Anti-Hash Test (100,000 multiples of 107827) ===\n");
    const int ADV_N = 100000;
    {
        MyMap m;
        mymap_init(&m, 16);
        double t0 = now_ms();
        for (int i = 0; i < ADV_N; i++) mymap_put(&m, (int64_t)i * 107827LL, i);
        double t1 = now_ms();
        mymap_free_all(&m);
        printf("hashmap.h (SplitMix64 + random seed): %7.2f ms\n", t1 - t0);
    }
    {
        khash_t(kh64) *h = kh_init(kh64);
        int absent;
        double t0 = now_ms();
        for (int i = 0; i < ADV_N; i++) {
            khint_t k = kh_put(kh64, h, (int64_t)i * 107827LL, &absent);
            kh_val(h, k) = i;
        }
        double t1 = now_ms();
        kh_destroy(kh64, h);
        printf("khash.h   (no anti-hash mixer):       %7.2f ms\n", t1 - t0);
    }

    free(keys);
    free(miss_keys);
    return sink == 42;
}
