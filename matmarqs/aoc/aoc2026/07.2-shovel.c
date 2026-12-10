#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>
#include <math.h> // sqrt
#include <assert.h> // assert
#include <string.h> // strstr

#define DEBUG

#include "utils.h"
IMPLEMENT_UTILS();

typedef struct {
    int x;
    int y;
} point_2d_t;

typedef enum {
    IS_AT,
    IS_BETWEEN,
    IS_FROM
} depend_type_t;

#define MAX_DEPEND 4

typedef struct {
    bool resolved;
    char *depends[MAX_DEPEND][2];
    depend_type_t depend_type[MAX_DEPEND];
    int num_depends;
    int X[MAX_DEPEND];
    int Y[MAX_DEPEND];
    int order_out;
    int order_in;
} entry_t;

#include "hashmap.h"
INT_STR_HASH_FUNCS();

DEFINE_HASHMAP(HashTable_t, hash, char *, entry_t *);
IMPLEMENT_HASHMAP(HashTable_t, hash, char *, entry_t *, str_hash, str_equals);

DEFINE_HASHMAP(HashTable_int_t, hashint, char *, int);
IMPLEMENT_HASHMAP(HashTable_int_t, hashint, char *, int, str_hash, str_equals);

DEFINE_HASHMAP(HashTable_str_t, hashstr, char *, char *);
IMPLEMENT_HASHMAP(HashTable_str_t, hashstr, char *, char *, str_hash, str_equals);

void hash_update_entry(HashTable_t *table,
                    char *ABC, char *DEF, char *GHI,
                    depend_type_t type, int X, int Y,
                    bool resolved,
                    int order_out, int order_in) {
    entry_t *current_entry;
    if (!hash_get(table, ABC, NULL, &current_entry)) {
        // memory leak below, but we don't care
        entry_t *entry = malloc(sizeof(entry_t));
        *entry = (entry_t) {
            .resolved = resolved,
            .depends = {
                [0] = { DEF, GHI }
            },
            .depend_type = {
                [0] = type
            },
            .num_depends = 1,
            .X = { [0] = X },
            .Y = { [0] = Y },
            .order_out = order_out,
            .order_in = order_in
        };
        hash_set(table, strdup(ABC), entry);
    }
    else {
        if (type == IS_AT) {
            *current_entry = (entry_t) {
                .resolved = true,
                .depends = {
                    [0] = { NULL, NULL }
                },
                .depend_type = { [0] = IS_AT },
                .num_depends = 1,
                .X = { [0] = X },
                .Y = { [0] = Y },
                .order_out = 0,
                .order_in = 0
            };
        }
        else if (!current_entry->resolved) {
            int idx = current_entry->num_depends;
            current_entry->depends[idx][0] = DEF;
            current_entry->depends[idx][1] = GHI;
            current_entry->X[idx] = X;
            current_entry->Y[idx] = Y;
            current_entry->num_depends++;
            current_entry->order_out += order_out;
            current_entry->order_in += order_in;
        }
    }
}

void hash_add_out(HashTable_t *table,
                  char *ABC, char *DEF, char *GHI,
                  depend_type_t type, int X, int Y) {
    if (type == IS_AT) {
        hash_update_entry(table, ABC, NULL, NULL,
                       IS_AT, X, Y,
                       true,
                       0, 0);
    }
    else if (type == IS_BETWEEN) {
        // ABC -> DEF, GHI
        hash_update_entry(table, ABC, DEF, GHI,
                       IS_BETWEEN, 0, 0,
                       false,
                       1, 1);
        // DEF -> ABC, GHI
        hash_update_entry(table, DEF, ABC, GHI,
                       IS_BETWEEN, 0, 0,
                       false,
                       1, 1);
        // GHI -> DEF, ABC
        hash_update_entry(table, GHI, DEF, ABC,
                       IS_BETWEEN, 0, 0,
                       false,
                       1, 1);
    }
    else if (type == IS_FROM) {
        // ABC -> DEF
        hash_update_entry(table, ABC, DEF, NULL,
                       IS_FROM, X, Y,
                       false,
                       1, 1);
        // DEF -> ABC
        hash_update_entry(table, DEF, ABC, NULL,
                       IS_FROM, X, Y,
                       false,
                       1, 1);
    }
}

void process_line(char *line, HashTable_t *table) {
    if (strstr(line, " is at ")) {
        // ABC is at X,Y
        char ABC[10] = { 0 };
        int X, Y;
        sscanf(line, "%s is at %d,%d", ABC, &X, &Y);
        hash_add_out(table, ABC, NULL, NULL, IS_AT, X, Y);
        return;
    }
    else if (strstr(line, " is between ")) {
        // ABC is between DEF and GHI
        char ABC[10] = { 0 };
        char DEF[10] = { 0 };
        char GHI[10] = { 0 };
        sscanf(line, "%s is between %s and %s", ABC, DEF, GHI);
        hash_add_out(table, ABC, DEF, GHI, IS_BETWEEN, 0, 0);
    }
    else if (strstr(line, " is ")) {
        // ABC is X,Y from DEF
        char ABC[10] = { 0 };
        char DEF[10] = { 0 };
        int X, Y;
        sscanf(line, "%s is %d,%d from %s", ABC, &X, &Y, DEF);
        hash_add_out(table, ABC, DEF, NULL, IS_FROM, X, Y);
    }
    else {
        fprintf(stderr, "Unrecognized statement: %s", line);
        exit(EXIT_FAILURE);
    }
}

typedef struct {
    int dist;
    char *key;
} HeapNode_t;

/* Min-heap: "greater" means SMALLER dist (so it bubbles to the root) */
static inline int node_min_cmp(HeapNode_t a, HeapNode_t b) {
    if (a.dist != b.dist)
        return (a.dist < b.dist) - (a.dist > b.dist);  /* overflow-safe */
    return -strcmp(a.key, b.key);  /* tie-break, deterministic */
}

#include "heap.h"
DEFINE_HEAP(HeapMin_t, heapmin, HeapNode_t, node_min_cmp);

#define INFINITY INT_MAX

point_2d_t calculate(HashTable_t *table, char *s0) {
    HashTable_int_t *dist = hashint_init(100);
    HashTable_str_t *prev = hashstr_init(100);

    Queue_t *pq = heapmin_init(100);

    for (int i = 0; i < table->capacity; i++) {
        HashTable_t_Slot *slot = &(table->slots[i]);
        if (slot->state == HM_STATE_OCCUPIED) {
            hashint_set(dist, slot->key, INFINITY);
            hashstr_set(prev, slot->key, NULL);
            heapmin_insert(pq, (HeapNode_t) {INFINITY, slot->key} );
        }
    }
    hashint_set(dist, s0, 0);

    while (!heapmin_is_empty(pq)) {
        HeapNode_t node = heapmin_extract(pq);
        char *key = node.key;
        for (int i =
    }

    entry_t *u0;
    if (!hash_get(table, s0, NULL, &u0)) {
        fprintf(stderr, "Could not get %s from hash table\n", s0);
        exit(EXIT_FAILURE);
    }
    depend_type_t type = u0->depend_type;
    if (type == IS_AT) {
        return (point_2d_t) { .x = u0->X, .y = u0->Y };
    }
    else if (type == IS_FROM) {
        if (u0->resolved) {
            return (point_2d_t) { .x = u0->X, .y = u0->Y };
        }
        else {
            char *s1 = u0->depends[0];
            entry_t *u1;
            if (!hash_get(table, s1, NULL, &u1)) {
                fprintf(stderr, "Could not get %s from hash table\n", s1);
                exit(EXIT_FAILURE);
            }
            point_2d_t p1 = calculate(table, s1);
            u0->X = u0->X + p1.x;
            u0->Y = u0->Y + p1.y;
            u0->resolved = true;
            return (point_2d_t) { .x = u0->X, .y = u0->Y };
        }
    }
    else /* if (type == IS_BETWEEN */ {
        if (u0->resolved) {
            return (point_2d_t) { .x = u0->X, .y = u0->Y };
        }
        else {
            char *s1 = u0->depends[0];
            char *s2 = u0->depends[1];
            entry_t *u1;
            entry_t *u2;
            if (!hash_get(table, s1, NULL, &u1)) {
                fprintf(stderr, "Could not get %s from hash table\n", s1);
                exit(EXIT_FAILURE);
            }
            if (!hash_get(table, s2, NULL, &u2)) {
                fprintf(stderr, "Could not get %s from hash table\n", s2);
                exit(EXIT_FAILURE);
            }
            point_2d_t p1 = calculate(table, s1);
            point_2d_t p2 = calculate(table, s2);
            u0->X = (p1.x + p2.x) / 2;
            u0->Y = (p1.y + p2.y) / 2;
            u0->resolved = true;
            return (point_2d_t) { .x = u0->X, .y = u0->Y };
        }
    }

    //hashint_free(dist);
    //hashint_free(prev);
}

int main(int argc, char *argv[]) {
    FILE *fp = get_input_file(argc, argv);

    HashTable_t *table = hash_init(100);

    char *line = NULL;
    size_t size = 0;
    int nread = -1;
    while ((nread = getline(&line, &size, fp)) != -1) {
        process_line(line, table);
    }
    free(line);

    //point_2d_t p = calculate(table, "SHOVEL");
    //printf("SHOVEL = %d,%d\n", p.x, p.y);

    // iterate the hash table
    char *key_max_order_out = NULL;
    int max_order_out = 0;
    char *key_max_order_in = NULL;
    int max_order_in = 0;
    for (int i = 0; i < table->capacity; i++) {
        HashTable_t_Slot *slot = &(table->slots[i]);
        if (slot->state == HM_STATE_OCCUPIED) {
            if (slot->val->order_out > max_order_out) {
                key_max_order_out = slot->key;
                max_order_out = slot->val->order_out;
            }
            if (slot->val->order_in > max_order_in) {
                key_max_order_in = slot->key;
                max_order_in = slot->val->order_in;
            }
        }
    }

    DPRINTF("max_order_out is %d on: %s\n", max_order_out, key_max_order_out);
    DPRINTF("max_order_in is %d on: %s\n", max_order_in, key_max_order_in);

    hash_free(table);

    /*
      We need to construct a linear system matrix.

      A is at 10606,13707
      B is +17,-161 from A
      C is -91,+60 from D
      E is at 10379,13888
      G is +0,-0 from H
      SHOVEL is between F and C
      F is at 9960,13817
      D is between E and B

      tanto a linha quanto a coluna H devem ser desconsideradas
      A  B  C  D  E  F  G  H SHOVEL
      A:      [  1  0  0  0  0  0  0  0  0 ] = [ 10606, 13707 ]
      B:      [ -1  1  0  0  0  0  0  0  0 ] = [    17,  -161 ]
      C:      [  0  0  1 -1  0  0  0  0  0 ] = [   -91,    60 ]
      D:      [  0 -1  0  2 -1  0  0  0  0 ] = [     0,     0 ]
      E:      [  0  0  0  0  1  0  0  0  0 ] = [ 10379, 13888 ]
      F:      [  0  0  0  0  0  1  0  0  0 ] = [  9960, 13817 ]
      G:      [  0  0  0  0  0  0  1 -1  0 ] = [     0,     0 ]
      H:      [      esta linha deve ser desconsiderada       ]
      SHOVEL: [  0  0 -1  0  0 -1  0  0  2 ] = [     0,     0 ]

      como é um sistema linear mais simples, podemos montar um grafo:
      +--> E (ok!)
      |+--> C --> D
      |           +--> B +--> A (ok!)
      SHOVEL
      +--> F (ok!)
    */

    return 0;
}
