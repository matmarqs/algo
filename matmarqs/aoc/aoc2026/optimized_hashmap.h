#ifndef HASHMAP_H
#define HASHMAP_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(__GNUC__) || defined(__clang__)
#define HMAP_FN static inline __attribute__((unused))
#else
#define HMAP_FN static inline
#endif

/* =========================================================================
 * 1. Portable Anti-Hash 64-Bit Mixers (SplitMix64 + SWAR Single-Pass String)
 * ========================================================================= */

HMAP_FN uint64_t hmap_seed(void) {
    static uint64_t counter = 0x9E3779B97F4A7C15ULL;
    uint64_t stack_entropy = (uint64_t)(uintptr_t)&counter;
    uint64_t x = (uint64_t)time(NULL) ^ ((uint64_t)clock() << 21) ^
        stack_entropy ^ (++counter * 0xBF58476D1CE4E5B9ULL);
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

HMAP_FN uint64_t hmap_hash_u64(uint64_t x, uint64_t seed) {
    x += seed + 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

/* Single-pass SWAR 8-byte string hasher (zero strlen pass, page-boundary safe) */
HMAP_FN uint64_t hmap_hash_str(const char *s, uint64_t seed) {
    const unsigned char *p = (const unsigned char *)s;
    uint64_t h = seed ^ 0x9E3779B97F4A7C15ULL;

    /* Align to 8-byte boundary safely */
    while (((uintptr_t)p & 7U) != 0) {
        unsigned char c = *p;
        if (c == 0) goto finish;
        h = (h ^ c) * 0x100000001B3ULL;
        p++;
    }

    /* Read 8 aligned bytes at a time (guaranteed within same 4KB memory page) */
    for (;;) {
        uint64_t w;
        memcpy(&w, p, 8);
        /* Check if any of the 8 bytes is '\0' */
        uint64_t has_zero = (w - 0x0101010101010101ULL) & ~w & 0x8080808080808080ULL;
        if (has_zero) {
            while (*p) {
                h = (h ^ (unsigned char)(*p++)) * 0x100000001B3ULL;
            }
            break;
        }
        h = (h ^ w) * 0xBF58476D1CE4E5B9ULL;
        h ^= h >> 29;
        p += 8;
    }

finish:
    h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ULL;
    h = (h ^ (h >> 27)) * 0x94D049BB133111EBULL;
    return h ^ (h >> 31);
}

#define HMAP_HASH_INT(k, seed)  hmap_hash_u64((uint64_t)(k), (seed))
#define HMAP_EQ_INT(a, b)       ((a) == (b))

/* 2-bit per bucket metadata helpers (16 buckets per uint32_t word):
 * 0b10 (2) = empty, 0b00 (0) = occupied, 0b01 (1) = tombstone */
#define __HM_EMPTY(f, i)    (((f)[(i) >> 4] >> (((i) & 15) << 1)) & 2U)
#define __HM_DEL(f, i)      (((f)[(i) >> 4] >> (((i) & 15) << 1)) & 1U)
#define __HM_OCC(f, i)      (!(((f)[(i) >> 4] >> (((i) & 15) << 1)) & 3U))
#define __HM_SET_OCC(f, i)  ((f)[(i) >> 4] &= ~(3U << (((i) & 15) << 1)))
#define __HM_SET_DEL(f, i)  ((f)[(i) >> 4] = ((f)[(i) >> 4] & ~(3U << (((i) & 15) << 1))) | (1U << (((i) & 15) << 1)))
#define __HM_WORDS(cap)     ((size_t)((cap) < 16 ? 1 : ((cap) >> 4)))

/* =========================================================================
 * 2. Generic Open-Addressing HashMap (SoA Layout for Value Types)
 * ========================================================================= */

#define DEFINE_HASHMAP(Name, prefix, K, V, HASH_FN, EQ_FN)              \
    typedef struct {                                                    \
        K *keys;                                                        \
        V *vals;                                                        \
        uint32_t *flags;                                                \
        int cap;                                                        \
        int mask;                                                       \
        int size;                                                       \
        int used;                                                       \
        int upper_bound;                                                \
        uint64_t seed;                                                  \
    } Name;                                                             \
                                                                        \
    HMAP_FN void prefix##_init(Name *m, int init_cap) {                 \
        if (init_cap < 8) init_cap = 8;                                 \
        int cap = 16;                                                   \
        while (cap < init_cap * 2 && cap < (1 << 29)) cap <<= 1;        \
        m->cap = cap;                                                   \
        m->mask = cap - 1;                                              \
        m->size = 0;                                                    \
        m->used = 0;                                                    \
        m->upper_bound = (int)((int64_t)cap * 65 / 100);                \
        m->seed = hmap_seed();                                          \
        m->keys = (K *)malloc((size_t)cap * sizeof(K));                 \
        m->vals = (V *)malloc((size_t)cap * sizeof(V));                 \
        m->flags = (uint32_t *)malloc(__HM_WORDS(cap) * sizeof(uint32_t)); \
        memset(m->flags, 0xAA, __HM_WORDS(cap) * sizeof(uint32_t));     \
    }                                                                   \
                                                                        \
    HMAP_FN void prefix##_reset(Name *m) {                              \
        if (m->flags && m->cap > 0) {                                   \
            memset(m->flags, 0xAA, __HM_WORDS(m->cap) * sizeof(uint32_t)); \
        }                                                               \
        m->size = 0;                                                    \
        m->used = 0;                                                    \
    }                                                                   \
                                                                        \
    HMAP_FN void prefix##_free_all(Name *m) {                           \
        free(m->keys);                                                  \
        free(m->vals);                                                  \
        free(m->flags);                                                 \
        m->keys = NULL;                                                 \
        m->vals = NULL;                                                 \
        m->flags = NULL;                                                \
        m->cap = 0;                                                     \
        m->mask = 0;                                                    \
        m->size = 0;                                                    \
        m->used = 0;                                                    \
        m->upper_bound = 0;                                             \
    }                                                                   \
                                                                        \
    HMAP_FN void prefix##_rehash(Name *m, int new_cap) {                \
        K *old_keys = m->keys;                                          \
        V *old_vals = m->vals;                                          \
        uint32_t *old_flags = m->flags;                                 \
        int old_cap = m->cap;                                           \
                                                                        \
        m->cap = new_cap;                                               \
        m->mask = new_cap - 1;                                          \
        m->size = 0;                                                    \
        m->used = 0;                                                    \
        m->upper_bound = (int)((int64_t)new_cap * 65 / 100);            \
        m->keys = (K *)malloc((size_t)new_cap * sizeof(K));             \
        m->vals = (V *)malloc((size_t)new_cap * sizeof(V));             \
        m->flags = (uint32_t *)malloc(__HM_WORDS(new_cap) * sizeof(uint32_t)); \
        memset(m->flags, 0xAA, __HM_WORDS(new_cap) * sizeof(uint32_t)); \
                                                                        \
        for (int i = 0; i < old_cap; i++) {                             \
            if (__HM_OCC(old_flags, i)) {                               \
                int idx = (int)(HASH_FN(old_keys[i], m->seed) & (uint64_t)m->mask); \
                int step = 0;                                           \
                while (!__HM_EMPTY(m->flags, idx)) {                    \
                    idx = (idx + (++step)) & m->mask;                   \
                }                                                       \
                m->keys[idx] = old_keys[i];                             \
                m->vals[idx] = old_vals[i];                             \
                __HM_SET_OCC(m->flags, idx);                            \
                m->size++;                                              \
                m->used++;                                              \
            }                                                           \
        }                                                               \
        free(old_keys);                                                 \
        free(old_vals);                                                 \
        free(old_flags);                                                \
    }                                                                   \
                                                                        \
    HMAP_FN int prefix##_find(const Name *m, K key) {                   \
        if (m->size == 0) return -1;                                    \
        int idx = (int)(HASH_FN(key, m->seed) & (uint64_t)m->mask);     \
        int step = 0;                                                   \
        while (!__HM_EMPTY(m->flags, idx)) {                            \
            if (!__HM_DEL(m->flags, idx) && EQ_FN(m->keys[idx], key)) { \
                return idx;                                             \
            }                                                           \
            idx = (idx + (++step)) & m->mask;                           \
        }                                                               \
        return -1;                                                      \
    }                                                                   \
                                                                        \
    HMAP_FN int prefix##_has(const Name *m, K key) {                    \
        return prefix##_find(m, key) != -1;                             \
    }                                                                   \
                                                                        \
    HMAP_FN int prefix##_slot(Name *m, K key, V default_val) {          \
        if (m->used >= m->upper_bound) {                                \
            prefix##_rehash(m, m->cap * 2);                             \
        }                                                               \
        int idx = (int)(HASH_FN(key, m->seed) & (uint64_t)m->mask);     \
        int first_tomb = -1;                                            \
        int step = 0;                                                   \
        while (!__HM_EMPTY(m->flags, idx)) {                            \
            if (__HM_DEL(m->flags, idx)) {                              \
                if (first_tomb == -1) first_tomb = idx;                 \
            } else if (EQ_FN(m->keys[idx], key)) {                      \
                return idx;                                             \
            }                                                           \
            idx = (idx + (++step)) & m->mask;                           \
        }                                                               \
        if (first_tomb != -1) {                                         \
            idx = first_tomb;                                           \
        } else {                                                        \
            m->used++;                                                  \
        }                                                               \
        m->keys[idx] = key;                                             \
        m->vals[idx] = default_val;                                     \
        __HM_SET_OCC(m->flags, idx);                                    \
        m->size++;                                                      \
        return idx;                                                     \
    }                                                                   \
                                                                        \
    HMAP_FN int prefix##_put(Name *m, K key, V val) {                   \
        int idx = prefix##_slot(m, key, val);                           \
        m->vals[idx] = val;                                             \
        return idx;                                                     \
    }                                                                   \
                                                                        \
    HMAP_FN V prefix##_get_or(const Name *m, K key, V fallback) {       \
        int idx = prefix##_find(m, key);                                \
        return idx != -1 ? m->vals[idx] : fallback;                     \
    }                                                                   \
                                                                        \
    HMAP_FN int prefix##_del(Name *m, K key) {                          \
        int idx = prefix##_find(m, key);                                \
        if (idx == -1) return 0;                                        \
        __HM_SET_DEL(m->flags, idx);                                    \
        m->size--;                                                      \
        return 1;                                                       \
    }                                                                   \
                                                                        \
    HMAP_FN int prefix##_empty(const Name *m) {                         \
        return m->size == 0;                                            \
    }

/* =========================================================================
 * 3. Specialized String HashMap (Single Cache-Line Bucket + SWAR Hash)
 * ========================================================================= */

#define DEFINE_STR_HASHMAP(Name, prefix, V)                             \
    typedef struct {                                                    \
        uint64_t hash;                                                  \
        const char *key;                                                \
        V val;                                                          \
    } Name##_Entry;                                                     \
                                                                        \
    typedef struct {                                                    \
        Name##_Entry *entries;                                          \
        uint32_t *flags;                                                \
        int cap;                                                        \
        int mask;                                                       \
        int size;                                                       \
        int used;                                                       \
        int upper_bound;                                                \
        uint64_t seed;                                                  \
    } Name;                                                             \
                                                                        \
    HMAP_FN void prefix##_init(Name *m, int init_cap) {                 \
        if (init_cap < 8) init_cap = 8;                                 \
        int cap = 16;                                                   \
        while (cap < init_cap * 2 && cap < (1 << 29)) cap <<= 1;        \
        m->cap = cap;                                                   \
        m->mask = cap - 1;                                              \
        m->size = 0;                                                    \
        m->used = 0;                                                    \
        m->upper_bound = (int)((int64_t)cap * 65 / 100);                \
        m->seed = hmap_seed();                                          \
        m->entries = (Name##_Entry *)malloc((size_t)cap * sizeof(Name##_Entry)); \
        m->flags = (uint32_t *)malloc(__HM_WORDS(cap) * sizeof(uint32_t)); \
        memset(m->flags, 0xAA, __HM_WORDS(cap) * sizeof(uint32_t));     \
    }                                                                   \
                                                                        \
    HMAP_FN void prefix##_reset(Name *m) {                              \
        if (m->flags && m->cap > 0) {                                   \
            memset(m->flags, 0xAA, __HM_WORDS(m->cap) * sizeof(uint32_t)); \
        }                                                               \
        m->size = 0;                                                    \
        m->used = 0;                                                    \
    }                                                                   \
                                                                        \
    HMAP_FN void prefix##_free_all(Name *m) {                           \
        free(m->entries);                                               \
        free(m->flags);                                                 \
        m->entries = NULL;                                              \
        m->flags = NULL;                                                \
        m->cap = 0;                                                     \
        m->mask = 0;                                                    \
        m->size = 0;                                                    \
        m->used = 0;                                                    \
        m->upper_bound = 0;                                             \
    }                                                                   \
                                                                        \
    HMAP_FN void prefix##_rehash(Name *m, int new_cap) {                \
        Name##_Entry *old_entries = m->entries;                         \
        uint32_t *old_flags = m->flags;                                 \
        int old_cap = m->cap;                                           \
                                                                        \
        m->cap = new_cap;                                               \
        m->mask = new_cap - 1;                                          \
        m->size = 0;                                                    \
        m->used = 0;                                                    \
        m->upper_bound = (int)((int64_t)new_cap * 65 / 100);            \
        m->entries = (Name##_Entry *)malloc((size_t)new_cap * sizeof(Name##_Entry)); \
        m->flags = (uint32_t *)malloc(__HM_WORDS(new_cap) * sizeof(uint32_t)); \
        memset(m->flags, 0xAA, __HM_WORDS(new_cap) * sizeof(uint32_t)); \
                                                                        \
        for (int i = 0; i < old_cap; i++) {                             \
            if (__HM_OCC(old_flags, i)) {                               \
                uint64_t h = old_entries[i].hash;                       \
                int idx = (int)(h & (uint64_t)m->mask);                 \
                int step = 0;                                           \
                while (!__HM_EMPTY(m->flags, idx)) {                    \
                    idx = (idx + (++step)) & m->mask;                   \
                }                                                       \
                m->entries[idx] = old_entries[i];                       \
                __HM_SET_OCC(m->flags, idx);                            \
                m->size++;                                              \
                m->used++;                                              \
            }                                                           \
        }                                                               \
        free(old_entries);                                              \
        free(old_flags);                                                \
    }                                                                   \
                                                                        \
    HMAP_FN int prefix##_find(const Name *m, const char *key) {         \
        if (m->size == 0) return -1;                                    \
        uint64_t h = hmap_hash_str(key, m->seed);                       \
        int idx = (int)(h & (uint64_t)m->mask);                         \
        int step = 0;                                                   \
        while (!__HM_EMPTY(m->flags, idx)) {                            \
            if (!__HM_DEL(m->flags, idx) &&                             \
                m->entries[idx].hash == h &&                            \
                strcmp(m->entries[idx].key, key) == 0) {                \
                return idx;                                             \
            }                                                           \
            idx = (idx + (++step)) & m->mask;                           \
        }                                                               \
        return -1;                                                      \
    }                                                                   \
                                                                        \
    HMAP_FN int prefix##_has(const Name *m, const char *key) {          \
        return prefix##_find(m, key) != -1;                             \
    }                                                                   \
                                                                        \
    HMAP_FN int prefix##_slot(Name *m, const char *key, V default_val) { \
        if (m->used >= m->upper_bound) {                                \
            prefix##_rehash(m, m->cap * 2);                             \
        }                                                               \
        uint64_t h = hmap_hash_str(key, m->seed);                       \
        int idx = (int)(h & (uint64_t)m->mask);                         \
        int first_tomb = -1;                                            \
        int step = 0;                                                   \
        while (!__HM_EMPTY(m->flags, idx)) {                            \
            if (__HM_DEL(m->flags, idx)) {                              \
                if (first_tomb == -1) first_tomb = idx;                 \
            } else if (m->entries[idx].hash == h && strcmp(m->entries[idx].key, key) == 0) { \
                return idx;                                             \
            }                                                           \
            idx = (idx + (++step)) & m->mask;                           \
        }                                                               \
        if (first_tomb != -1) {                                         \
            idx = first_tomb;                                           \
        } else {                                                        \
            m->used++;                                                  \
        }                                                               \
        m->entries[idx].hash = h;                                       \
        m->entries[idx].key = key;                                      \
        m->entries[idx].val = default_val;                              \
        __HM_SET_OCC(m->flags, idx);                                    \
        m->size++;                                                      \
        return idx;                                                     \
    }                                                                   \
                                                                        \
    HMAP_FN int prefix##_put(Name *m, const char *key, V val) {         \
        int idx = prefix##_slot(m, key, val);                           \
        m->entries[idx].val = val;                                      \
        return idx;                                                     \
    }                                                                   \
                                                                        \
    HMAP_FN V prefix##_get_or(const Name *m, const char *key, V fallback) { \
        int idx = prefix##_find(m, key);                                \
        return idx != -1 ? m->entries[idx].val : fallback;              \
    }                                                                   \
                                                                        \
    HMAP_FN int prefix##_del(Name *m, const char *key) {                \
        int idx = prefix##_find(m, key);                                \
        if (idx == -1) return 0;                                        \
        __HM_SET_DEL(m->flags, idx);                                    \
        m->size--;                                                      \
        return 1;                                                       \
    }                                                                   \
                                                                        \
    HMAP_FN int prefix##_empty(const Name *m) {                         \
        return m->size == 0;                                            \
    }

#define DEFINE_INT_HASHMAP(Name, prefix, K, V)                      \
    DEFINE_HASHMAP(Name, prefix, K, V, HMAP_HASH_INT, HMAP_EQ_INT)

#define hmap_each(idx, m)                       \
    for ((idx) = 0; (idx) < (m)->cap; (idx)++)  \
        if (__HM_OCC((m)->flags, (idx)))

#endif /* HASHMAP_H */
