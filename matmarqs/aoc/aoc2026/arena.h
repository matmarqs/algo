#ifndef ARENA_H
#define ARENA_H

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#define ARENA_FN static inline __attribute__((unused))
#else
#define ARENA_FN static inline
#endif

typedef struct arena_block {
    struct arena_block *next;
    size_t cap;
    size_t used;
    unsigned char data[];
} arena_block_t;

typedef struct {
    arena_block_t *head;
    size_t default_cap;
} Arena;

ARENA_FN void arena_init(Arena *a, size_t init_cap) {
    if (init_cap < 4096) init_cap = 4096;
    a->default_cap = init_cap;
    a->head = (arena_block_t *)malloc(sizeof(arena_block_t) + init_cap);
    a->head->next = NULL;
    a->head->cap = init_cap;
    a->head->used = 0;
}

ARENA_FN void *arena_alloc(Arena *a, size_t size) {
    size = (size + 7) & ~(size_t)7; /* 8-byte alignment for all C99 types */
    arena_block_t *b = a->head;
    if (!b || b->used + size > b->cap) {
        size_t cap = b ? b->cap * 2 : a->default_cap;
        if (cap < size) cap = size * 2;
        arena_block_t *nb = (arena_block_t *)malloc(sizeof(arena_block_t) + cap);
        nb->next = b;
        nb->cap = cap;
        nb->used = 0;
        a->head = nb;
        b = nb;
    }
    void *ptr = b->data + b->used;
    b->used += size;
    return ptr;
}

ARENA_FN char *arena_dup(Arena *a, const char *s) {
    size_t len = strlen(s);
    char *dst = (char *)arena_alloc(a, len + 1);
    memcpy(dst, s, len + 1);
    return dst;
}

/* Keep largest block and free older blocks for fast reuse */
ARENA_FN void arena_reset(Arena *a) {
    if (!a->head) return;
    arena_block_t *cur = a->head->next;
    while (cur) {
        arena_block_t *nxt = cur->next;
        free(cur);
        cur = nxt;
    }
    a->head->next = NULL;
    a->head->used = 0;
}

ARENA_FN void arena_free_all(Arena *a) {
    arena_block_t *cur = a->head;
    while (cur) {
        arena_block_t *nxt = cur->next;
        free(cur);
        cur = nxt;
    }
    a->head = NULL;
}

#define arena_new(arena_ptr, T) ((T *)arena_alloc((arena_ptr), sizeof(T)))

#endif /* ARENA_H */
