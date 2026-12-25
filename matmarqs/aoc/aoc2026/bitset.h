#ifndef BITSET_H
#define BITSET_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#define BSET_FN static inline __attribute__((unused))
#else
#define BSET_FN static inline
#endif

typedef struct {
    uint64_t *words;
    int n_bits;
    int n_words;
} Bitset;

BSET_FN void bset_init(Bitset *b, int n_bits) {
    if (n_bits < 64) n_bits = 64;
    b->n_bits = n_bits;
    b->n_words = (n_bits + 63) >> 6;
    b->words = (uint64_t *)calloc((size_t)b->n_words, sizeof(uint64_t));
}

BSET_FN void bset_reset(Bitset *b) {
    if (b->words) memset(b->words, 0, (size_t)b->n_words * sizeof(uint64_t));
}

BSET_FN void bset_free_all(Bitset *b) {
    free(b->words);
    b->words = NULL;
    b->n_bits = 0;
    b->n_words = 0;
}

BSET_FN void bset_set(Bitset *b, int i)   { b->words[i >> 6] |=  (1ULL << (i & 63)); }
BSET_FN void bset_clear(Bitset *b, int i) { b->words[i >> 6] &= ~(1ULL << (i & 63)); }
BSET_FN void bset_flip(Bitset *b, int i)  { b->words[i >> 6] ^=  (1ULL << (i & 63)); }
BSET_FN int  bset_test(const Bitset *b, int i) {
    return (int)((b->words[i >> 6] >> (i & 63)) & 1ULL);
}

/* Portable 64-bit popcount */
BSET_FN int __bset_pop64(uint64_t x) {
    x -= (x >> 1) & 0x5555555555555555ULL;
    x = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
    x = (x + (x >> 4)) & 0x0F0F0F0F0F0F0F0FULL;
    return (int)((x * 0x0101010101010101ULL) >> 56);
}

BSET_FN int bset_count(const Bitset *b) {
    int total = 0;
    for (int i = 0; i < b->n_words; i++) total += __bset_pop64(b->words[i]);
    return total;
}

BSET_FN void bset_or(Bitset *dst, const Bitset *src) {
    int w = dst->n_words < src->n_words ? dst->n_words : src->n_words;
    for (int i = 0; i < w; i++) dst->words[i] |= src->words[i];
}

BSET_FN void bset_and(Bitset *dst, const Bitset *src) {
    int w = dst->n_words < src->n_words ? dst->n_words : src->n_words;
    for (int i = 0; i < w; i++) dst->words[i] &= src->words[i];
}

#endif /* BITSET_H */
