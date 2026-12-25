#define _POSIX_C_SOURCE 199309L
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "optimized_hashmap.h"
#include "khash.h"
#define STB_DS_IMPLEMENTATION
#include "stb_ds.h"
#include "uthash.h"

/* =========================================================================
 * Type Definitions for the 3 Regimes (Jackson Allan Methodology)
 * ========================================================================= */

typedef struct {
    uint64_t payload[7]; /* 56 bytes -> 64 bytes total with 8-byte key */
} BigVal;

/* Regime 1: int32 -> int32 */
DEFINE_INT_HASHMAP(HM32, hm32, int32_t, int32_t)
    KHASH_MAP_INIT_INT(kh32, int32_t)
    typedef struct {
        int32_t key;
        int32_t val;
        UT_hash_handle hh;
    } Ut32;

/* Regime 2: int64 -> 56-byte BigVal */
DEFINE_INT_HASHMAP(HMBig, hmbig, int64_t, BigVal)
    KHASH_MAP_INIT_INT64(khbig, BigVal)

/* Regime 3: 16-char C-string -> int64 */
    DEFINE_STR_HASHMAP(HMStr, hmstr, int64_t)
    KHASH_MAP_INIT_STR(khstr, int64_t)

    static double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
}

static uint64_t rng_state = 0x123456789ABCDEF0ULL;
static uint64_t rng_next(void) {
    uint64_t x = rng_state;
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    return rng_state = x;
}

static int cmp_double(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    return (da > db) - (da < db);
}

/* Return median of 5 trials to eliminate OS scheduling jitter */
static double median5(double arr[5]) {
    qsort(arr, 5, sizeof(double), cmp_double);
    return arr[2];
}

#define N 1000000
#define TRIALS 5

int main(void) {
    volatile uint64_t sink = 0;

    printf("==================================================================================\n");
    printf("SCIENTIFIC HASH TABLE BENCHMARK (N = %d, Median of %d Trials, -O3 -march=native)\n", N, TRIALS);
    printf("==================================================================================\n\n");

    /* =====================================================================
     * REGIME 1: 32-bit int key, 32-bit int value (8B/entry)
     * ===================================================================== */
    {
        int32_t *k_hit = (int32_t *)malloc((size_t)N * sizeof(int32_t));
        int32_t *k_miss = (int32_t *)malloc((size_t)N * sizeof(int32_t));
        for (int i = 0; i < N; i++) {
            k_hit[i] = (int32_t)(rng_next() | 1ULL);
            k_miss[i] = (int32_t)(rng_next() & ~1ULL);
        }

        double t_ins[4][TRIALS], t_hit[4][TRIALS], t_miss[4][TRIALS];
        double t_del[4][TRIALS], t_iter[4][TRIALS];

        for (int tr = 0; tr < TRIALS; tr++) {
            /* 1. hashmap.h v4 */
            {
                HM32 m;
                hm32_init(&m, 16);
                double t0 = now_ms();
                for (int i = 0; i < N; i++) hm32_put(&m, k_hit[i], i);
                double t1 = now_ms();

                uint64_t s = 0;
                for (int i = 0; i < N; i++) s += (uint32_t)hm32_get_or(&m, k_hit[i], 0);
                double t2 = now_ms();

                for (int i = 0; i < N; i++) s += (uint32_t)hm32_get_or(&m, k_miss[i], 0);
                double t3 = now_ms();

                int idx;
                hmap_each(idx, &m) s += (uint32_t)m.vals[idx];
                double t4 = now_ms();

                for (int i = 0; i < N; i += 2) hm32_del(&m, k_hit[i]);
                for (int i = 0; i < N; i += 2) hm32_put(&m, k_hit[i], i);
                double t5 = now_ms();

                sink ^= s;
                hm32_free_all(&m);
                t_ins[0][tr] = t1 - t0;
                t_hit[0][tr] = t2 - t1;
                t_miss[0][tr] = t3 - t2;
                t_iter[0][tr] = t4 - t3;
                t_del[0][tr] = t5 - t4;
            }

            /* 2. khash.h */
            {
                khash_t(kh32) *h = kh_init(kh32);
                int absent;
                double t0 = now_ms();
                for (int i = 0; i < N; i++) {
                    khint_t k = kh_put(kh32, h, k_hit[i], &absent);
                    kh_val(h, k) = i;
                }
                double t1 = now_ms();

                uint64_t s = 0;
                for (int i = 0; i < N; i++) {
                    khint_t k = kh_get(kh32, h, k_hit[i]);
                    if (k != kh_end(h)) s += (uint32_t)kh_val(h, k);
                }
                double t2 = now_ms();

                for (int i = 0; i < N; i++) {
                    khint_t k = kh_get(kh32, h, k_miss[i]);
                    if (k != kh_end(h)) s += (uint32_t)kh_val(h, k);
                }
                double t3 = now_ms();

                for (khint_t k = kh_begin(h); k != kh_end(h); ++k) {
                    if (kh_exist(h, k)) s += (uint32_t)kh_val(h, k);
                }
                double t4 = now_ms();

                for (int i = 0; i < N; i += 2) {
                    khint_t k = kh_get(kh32, h, k_hit[i]);
                    if (k != kh_end(h)) kh_del(kh32, h, k);
                }
                for (int i = 0; i < N; i += 2) {
                    khint_t k = kh_put(kh32, h, k_hit[i], &absent);
                    kh_val(h, k) = i;
                }
                double t5 = now_ms();

                sink ^= s;
                kh_destroy(kh32, h);
                t_ins[1][tr] = t1 - t0;
                t_hit[1][tr] = t2 - t1;
                t_miss[1][tr] = t3 - t2;
                t_iter[1][tr] = t4 - t3;
                t_del[1][tr] = t5 - t4;
            }

            /* 3. stb_ds.h */
            {
                struct {
                    int32_t key;
                    int32_t value;
                } *tbl = NULL;
                double t0 = now_ms();
                for (int i = 0; i < N; i++) hmput(tbl, k_hit[i], i);
                double t1 = now_ms();

                uint64_t s = 0;
                for (int i = 0; i < N; i++) s += (uint32_t)hmget(tbl, k_hit[i]);
                double t2 = now_ms();

                for (int i = 0; i < N; i++) s += (uint32_t)hmget(tbl, k_miss[i]);
                double t3 = now_ms();

                for (ptrdiff_t i = 0; i < hmlen(tbl); i++) s += (uint32_t)tbl[i].value;
                double t4 = now_ms();

                for (int i = 0; i < N; i += 2) (void)hmdel(tbl, k_hit[i]);
                for (int i = 0; i < N; i += 2) hmput(tbl, k_hit[i], i);
                double t5 = now_ms();

                sink ^= s;
                hmfree(tbl);
                t_ins[2][tr] = t1 - t0;
                t_hit[2][tr] = t2 - t1;
                t_miss[2][tr] = t3 - t2;
                t_iter[2][tr] = t4 - t3;
                t_del[2][tr] = t5 - t4;
            }

            /* 4. uthash.h */
            {
                Ut32 *head = NULL;
                Ut32 *pool = (Ut32 *)malloc((size_t)(N + N / 2) * sizeof(Ut32));
                int pp = 0;
                double t0 = now_ms();
                for (int i = 0; i < N; i++) {
                    Ut32 *e = &pool[pp++];
                    e->key = k_hit[i];
                    e->val = i;
                    HASH_ADD(hh, head, key, sizeof(int32_t), e);
                }
                double t1 = now_ms();

                uint64_t s = 0;
                for (int i = 0; i < N; i++) {
                    Ut32 *e = NULL;
                    HASH_FIND(hh, head, &k_hit[i], sizeof(int32_t), e);
                    if (e) s += (uint32_t)e->val;
                }
                double t2 = now_ms();

                for (int i = 0; i < N; i++) {
                    Ut32 *e = NULL;
                    HASH_FIND(hh, head, &k_miss[i], sizeof(int32_t), e);
                    if (e) s += (uint32_t)e->val;
                }
                double t3 = now_ms();

                for (Ut32 *e = head; e != NULL; e = (Ut32 *)e->hh.next) {
                    s += (uint32_t)e->val;
                }
                double t4 = now_ms();

                for (int i = 0; i < N; i += 2) {
                    Ut32 *e = NULL;
                    HASH_FIND(hh, head, &k_hit[i], sizeof(int32_t), e);
                    if (e) HASH_DEL(head, e);
                }
                for (int i = 0; i < N; i += 2) {
                    Ut32 *e = &pool[pp++];
                    e->key = k_hit[i];
                    e->val = i;
                    HASH_ADD(hh, head, key, sizeof(int32_t), e);
                }
                double t5 = now_ms();

                sink ^= s;
                HASH_CLEAR(hh, head);
                free(pool);
                t_ins[3][tr] = t1 - t0;
                t_hit[3][tr] = t2 - t1;
                t_miss[3][tr] = t3 - t2;
                t_iter[3][tr] = t4 - t3;
                t_del[3][tr] = t5 - t4;
            }
        }

        const char *names[4] = { "hashmap.h v4", "khash.h", "stb_ds.h", "uthash.h" };
        printf("[REGIME 1: int32_t key -> int32_t value (8B/entry)]\n");
        printf("%-14s | %8s | %8s | %8s | %8s | %8s | %8s\n",
               "Library", "Insert", "Hit", "Miss", "Iterate", "Del+Ins", "TOTAL");
        printf("---------------+----------+----------+----------+----------+----------+---------\n");
        for (int i = 0; i < 4; i++) {
            double ins = median5(t_ins[i]);
            double hit = median5(t_hit[i]);
            double miss = median5(t_miss[i]);
            double it = median5(t_iter[i]);
            double del = median5(t_del[i]);
            printf("%-14s | %5.2f ms | %5.2f ms | %5.2f ms | %5.2f ms | %5.2f ms | %5.2f ms\n",
                   names[i], ins, hit, miss, it, del, ins + hit + miss + it + del);
        }
        printf("\n");
        free(k_hit);
        free(k_miss);
    }

    /* =====================================================================
     * REGIME 2: 64-bit int key, 56-byte struct value (64B cache-line entry)
     * ===================================================================== */
    {
        int64_t *k_hit = (int64_t *)malloc((size_t)N * sizeof(int64_t));
        int64_t *k_miss = (int64_t *)malloc((size_t)N * sizeof(int64_t));
        BigVal bv = {{1, 2, 3, 4, 5, 6, 7}};
        for (int i = 0; i < N; i++) {
            k_hit[i] = (int64_t)(rng_next() | 1ULL);
            k_miss[i] = (int64_t)(rng_next() & ~1ULL);
        }
        double t_ins[3][TRIALS], t_hit[3][TRIALS], t_miss[3][TRIALS];
        for (int tr = 0; tr < TRIALS; tr++) {
/* 1. hashmap.h v4 */
            {
                HMBig m;
                hmbig_init(&m, 16);
                double t0 = now_ms();
                for (int i = 0; i < N; i++) {
                    bv.payload[0] = (uint64_t)i;
                    hmbig_put(&m, k_hit[i], bv);
                }
                double t1 = now_ms();
                uint64_t s = 0;
                for (int i = 0; i < N; i++) {
                    int f = hmbig_find(&m, k_hit[i]);
                    if (f != -1) s += m.vals[f].payload[0];
                }
                double t2 = now_ms();
                for (int i = 0; i < N; i++) {
                    int f = hmbig_find(&m, k_miss[i]);
                    if (f != -1) s += m.vals[f].payload[0];
                }
                double t3 = now_ms();
                sink ^= s;
                hmbig_free_all(&m);
                t_ins[0][tr] = t1 - t0;
                t_hit[0][tr] = t2 - t1;
                t_miss[0][tr] = t3 - t2;
            }
/* 2. khash.h */
            {
                khash_t(khbig) *h = kh_init(khbig);
                int absent;
                double t0 = now_ms();
                for (int i = 0; i < N; i++) {
                    bv.payload[0] = (uint64_t)i;
                    khint_t k = kh_put(khbig, h, k_hit[i], &absent);
                    kh_val(h, k) = bv;
                }
                double t1 = now_ms();
                uint64_t s = 0;
                for (int i = 0; i < N; i++) {
                    khint_t k = kh_get(khbig, h, k_hit[i]);
                    if (k != kh_end(h)) s += kh_val(h, k).payload[0];
                }
                double t2 = now_ms();
                for (int i = 0; i < N; i++) {
                    khint_t k = kh_get(khbig, h, k_miss[i]);
                    if (k != kh_end(h)) s += kh_val(h, k).payload[0];
                }
                double t3 = now_ms();
                sink ^= s;
                kh_destroy(khbig, h);
                t_ins[1][tr] = t1 - t0;
                t_hit[1][tr] = t2 - t1;
                t_miss[1][tr] = t3 - t2;
            }
/* 3. stb_ds.h */
            {
                struct {
                    int64_t key;
                    BigVal value;
                } *tbl = NULL;
                double t0 = now_ms();
                for (int i = 0; i < N; i++) {
                    bv.payload[0] = (uint64_t)i;
                    hmput(tbl, k_hit[i], bv);
                }
                double t1 = now_ms();
                uint64_t s = 0;
                for (int i = 0; i < N; i++) {
                    ptrdiff_t f = hmgeti(tbl, k_hit[i]);
                    if (f != -1) s += tbl[f].value.payload[0];
                }
                double t2 = now_ms();
                for (int i = 0; i < N; i++) {
                    ptrdiff_t f = hmgeti(tbl, k_miss[i]);
                    if (f != -1) s += tbl[f].value.payload[0];
                }
                double t3 = now_ms();
                sink ^= s;
                hmfree(tbl);
                t_ins[2][tr] = t1 - t0;
                t_hit[2][tr] = t2 - t1;
                t_miss[2][tr] = t3 - t2;
            }
        }
        const char *names[3] = { "hashmap.h v4", "khash.h", "stb_ds.h" };
        printf("[REGIME 2: int64_t key -> 56B struct value (SoA cache-line isolation)]\n");
        printf("%-14s | %8s | %8s | %8s | %8s\n", "Library", "Insert", "Hit", "Miss", "TOTAL");
        printf("---------------+----------+----------+----------+---------\n");
        for (int i = 0; i < 3; i++) {
            double ins = median5(t_ins[i]);
            double hit = median5(t_hit[i]);
            double miss = median5(t_miss[i]);
            printf("%-14s | %5.2f ms | %5.2f ms | %5.2f ms | %5.2f ms\n",
                   names[i], ins, hit, miss, ins + hit + miss);
        }
        printf("\n");
        free(k_hit);
        free(k_miss);
    }
/* =====================================================================
 * REGIME 3: 16-char C-string keys -> int64_t value
 * ===================================================================== */
    {
        char (*s_hit)[16] = malloc((size_t)N * 16);
        char (*s_miss)[16] = malloc((size_t)N * 16);
        for (int i = 0; i < N; i++) {
            snprintf(s_hit[i], 16, "key_%011d", i);
            snprintf(s_miss[i], 16, "mis_%011d", i);
        }
        double t_ins[3][TRIALS], t_hit[3][TRIALS], t_miss[3][TRIALS];
        for (int tr = 0; tr < TRIALS; tr++) {
/* 1. hashmap.h v4 */
            {
                HMStr m;
                hmstr_init(&m, 16);
                double t0 = now_ms();
                for (int i = 0; i < N; i++) hmstr_put(&m, s_hit[i], i);
                double t1 = now_ms();
                uint64_t s = 0;
                for (int i = 0; i < N; i++) s += (uint64_t)hmstr_get_or(&m, s_hit[i], 0);
                double t2 = now_ms();
                for (int i = 0; i < N; i++) s += (uint64_t)hmstr_get_or(&m, s_miss[i], 0);
                double t3 = now_ms();
                sink ^= s;
                hmstr_free_all(&m);
                t_ins[0][tr] = t1 - t0;
                t_hit[0][tr] = t2 - t1;
                t_miss[0][tr] = t3 - t2;
            }
/* 2. khash.h */
            {
                khash_t(khstr) *h = kh_init(khstr);
                int absent;
                double t0 = now_ms();
                for (int i = 0; i < N; i++) {
                    khint_t k = kh_put(khstr, h, s_hit[i], &absent);
                    kh_val(h, k) = i;
                }
                double t1 = now_ms();
                uint64_t s = 0;
                for (int i = 0; i < N; i++) {
                    khint_t k = kh_get(khstr, h, s_hit[i]);
                    if (k != kh_end(h)) s += (uint64_t)kh_val(h, k);
                }
                double t2 = now_ms();
                for (int i = 0; i < N; i++) {
                    khint_t k = kh_get(khstr, h, s_miss[i]);
                    if (k != kh_end(h)) s += (uint64_t)kh_val(h, k);
                }
                double t3 = now_ms();
                sink ^= s;
                kh_destroy(khstr, h);
                t_ins[1][tr] = t1 - t0;
                t_hit[1][tr] = t2 - t1;
                t_miss[1][tr] = t3 - t2;
            }
/* 3. stb_ds.h */
            {
                struct {
                    char *key;
                    int64_t value;
                } *tbl = NULL;
                double t0 = now_ms();
                for (int i = 0; i < N; i++) shput(tbl, s_hit[i], i);
                double t1 = now_ms();
                uint64_t s = 0;
                for (int i = 0; i < N; i++) s += (uint64_t)shget(tbl, s_hit[i]);
                double t2 = now_ms();
                for (int i = 0; i < N; i++) s += (uint64_t)shget(tbl, s_miss[i]);
                double t3 = now_ms();
                sink ^= s;
                shfree(tbl);
                t_ins[2][tr] = t1 - t0;
                t_hit[2][tr] = t2 - t1;
                t_miss[2][tr] = t3 - t2;
            }
        }
        const char *names[3] = { "hashmap.h v4", "khash.h", "stb_ds.h" };
        printf("[REGIME 3: 16-char C-string key -> int64_t value]\n");
        printf("%-14s | %8s | %8s | %8s | %8s\n", "Library", "Insert", "Hit", "Miss", "TOTAL");
        printf("---------------+----------+----------+----------+---------\n");
        for (int i = 0; i < 3; i++) {
            double ins = median5(t_ins[i]);
            double hit = median5(t_hit[i]);
            double miss = median5(t_miss[i]);
            printf("%-14s | %5.2f ms | %5.2f ms | %5.2f ms | %5.2f ms\n",
                   names[i], ins, hit, miss, ins + hit + miss);
        }
        printf("\n");
        free(s_hit);
        free(s_miss);
    }
/* =====================================================================
 * REGIME 4: TRUE POWER-OF-2 ANTI-HASH KILLER ATTACK (i * 65536LL)
 * ===================================================================== */
    {
        const int ADV = 60000;
        printf("[REGIME 4: True Power-of-2 Anti-Hash Killer Test (%d keys: i * 65536LL)]\n", ADV);
        {
            HMBig m;
            hmbig_init(&m, 16);
            BigVal bv = {{0}};
            double t0 = now_ms();
            for (int i = 0; i < ADV; i++) hmbig_put(&m, (int64_t)i * 65536LL, bv);
            double t1 = now_ms();
            hmbig_free_all(&m);
            printf("hashmap.h v4 (SplitMix64 + random seed): %8.2f ms\n", t1 - t0);
        }
        {
            khash_t(khbig) *h = kh_init(khbig);
            int abs;
            BigVal bv = {{0}};
            double t0 = now_ms();
            for (int i = 0; i < ADV; i++) {
                khint_t k = kh_put(khbig, h, (int64_t)i * 65536LL, &abs);
                kh_val(h, k) = bv;
            }
            double t1 = now_ms();
            kh_destroy(khbig, h);
            printf("khash.h      (unmixed identity hash):    %8.2f ms\n", t1 - t0);
        }
    }
    return sink == 42;
}
