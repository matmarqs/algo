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

typedef long long ll;

typedef struct {
    ll x;
    ll y;
} point_2d_t;

typedef enum {
    IS_AT,          // ABC = (X, Y)
    IS_BETWEEN,     // ABC = (DEF + GHI) / 2
    IS_FROM,        // ABC = DEF + (X, Y)
    IS_FROM_REV,    // DEF = ABC - (X,  Y)
    IS_BETWEEN_REV, // DEF = 2 ABC - GHI or GHI = 2 ABC - DEF
} depend_type_t;

#define MAX_DEPEND 40

typedef struct {
    bool resolved;
    bool visited;
    char *depends[MAX_DEPEND][2];
    depend_type_t depend_type[MAX_DEPEND];
    ll num_depends;
    ll X[MAX_DEPEND];
    ll Y[MAX_DEPEND];
} entry_t;

#include "hashmap.h"
INT_STR_HASH_FUNCS();
DEFINE_HASHMAP(HashTable_t, hash, char *, entry_t *);
IMPLEMENT_HASHMAP(HashTable_t, hash, char *, entry_t *, str_hash, str_equals);

void hash_update_entry(HashTable_t *table,
                    char *ABC, char *DEF, char *GHI,
                    depend_type_t type, ll X, ll Y,
                    bool resolved) {
    entry_t *current_entry;
    if (!hash_get(table, ABC, NULL, &current_entry)) {
        // memory leak below, but we don't care
        entry_t *entry = malloc(sizeof(entry_t));
        *entry = (entry_t) {
            .resolved = resolved,
            .visited = false,
            .depends = {[0] = { DEF, GHI }},
            .depend_type = {[0] = type},
            .num_depends = (type == IS_AT) ? 0 : 1,
            .X = { [0] = X },
            .Y = { [0] = Y },
        };
        hash_set(table, ABC, entry);
    }
    else {
        if (type == IS_AT) {
            *current_entry = (entry_t) {
                .resolved = true,
                .visited = false,
                .depends = {[0] = { NULL, NULL }},
                .depend_type = { [0] = IS_AT },
                .num_depends = 0,
                .X = { [0] = X },
                .Y = { [0] = Y },
            };
        }
        else if (!current_entry->resolved) {
            int idx = current_entry->num_depends;
            current_entry->depends[idx][0] = DEF;
            current_entry->depends[idx][1] = GHI;
            current_entry->depend_type[idx] = type;
            current_entry->X[idx] = X;
            current_entry->Y[idx] = Y;
            current_entry->num_depends++;
        }
    }
}

void hash_add_triple(HashTable_t *table,
                  char *ABC, char *DEF, char *GHI,
                  depend_type_t type, ll X, ll Y) {
    if (type == IS_AT) {
        // ABC = (X, Y)
        hash_update_entry(table, ABC, NULL, NULL, IS_AT, X, Y, true);
    }
    else if (type == IS_BETWEEN) {
        // ABC -> (DEF + GHI)/2
        hash_update_entry(table, ABC, DEF, GHI, IS_BETWEEN, 0, 0, false);
        // DEF -> 2*ABC - GHI
        hash_update_entry(table, DEF, ABC, GHI, IS_BETWEEN_REV, 0, 0, false);
        // GHI -> 2*ABC - DEF
        hash_update_entry(table, GHI, ABC, DEF, IS_BETWEEN_REV, 0, 0, false);
    }
    else if (type == IS_FROM) {
        // ABC -> DEF + (X, Y)
        hash_update_entry(table, ABC, DEF, NULL, IS_FROM, X, Y, false);
        // DEF -> ABC - (X, Y)
        hash_update_entry(table, DEF, ABC, NULL, IS_FROM_REV, X, Y, false);
    }
}

void process_line(char *line, HashTable_t *table) {
    if (strstr(line, " is at ")) {
        // ABC is at X,Y
        char ABC[10] = { 0 };
        ll X, Y;
        sscanf(line, "%s is at %lld,%lld", ABC, &X, &Y);
        hash_add_triple(table, strdup(ABC), NULL, NULL, IS_AT, X, Y);
        return;
    }
    else if (strstr(line, " is between ")) {
        // ABC is between DEF and GHI
        char ABC[10] = { 0 };
        char DEF[10] = { 0 };
        char GHI[10] = { 0 };
        sscanf(line, "%s is between %s and %s", ABC, DEF, GHI);
        hash_add_triple(table, strdup(ABC), strdup(DEF), strdup(GHI), IS_BETWEEN, 0, 0);
    }
    else if (strstr(line, " is ")) {
        // ABC is X,Y from DEF
        char ABC[10] = { 0 };
        char DEF[10] = { 0 };
        ll X, Y;
        sscanf(line, "%s is %lld,%lld from %s", ABC, &X, &Y, DEF);
        hash_add_triple(table, strdup(ABC), strdup(DEF), NULL, IS_FROM, X, Y);
    }
    else {
        fprintf(stderr, "Unrecognized statement: %s", line);
        exit(EXIT_FAILURE);
    }
}

bool calculate(HashTable_t *table, char *s0, point_2d_t *p) {
    entry_t *u0;
    if (!hash_get(table, s0, NULL, &u0)) {
        fprintf(stderr, "Could not get %s from hash table\n", s0);
        exit(EXIT_FAILURE);
    }
    u0->visited = true;
    DPRINTF("Visiting %s\n", s0);
    if (u0->resolved) {
        *p = (point_2d_t) { .x = u0->X[0], .y = u0->Y[0] };
        return true;
    }
    for (int i = 0; i < u0->num_depends; i++) {
        depend_type_t type = u0->depend_type[i];
        /* type can't be IS_AT, because those are already resolved */
        if (type == IS_FROM || type == IS_FROM_REV) {
            char *s1 = u0->depends[i][0];
            entry_t *u1;
            if (!hash_get(table, s1, NULL, &u1)) {
                fprintf(stderr, "Could not get %s from hash table\n", s1);
                exit(EXIT_FAILURE);
            }
            if (u1->resolved || !u1->visited) {
                point_2d_t p1;
                if (!calculate(table, s1, &p1)) {
                    continue;
                }
                int sign = (type == IS_FROM) ? 1 : -1;
                u0->X[0] = sign * u0->X[i] + p1.x;
                u0->Y[0] = sign * u0->Y[i] + p1.y;
                u0->resolved = true;
                *p = (point_2d_t) { .x = u0->X[0], .y = u0->Y[0] };
                return true;
            }
        }
        else if (type == IS_BETWEEN || type == IS_BETWEEN_REV) {
            char *s1 = u0->depends[i][0];
            char *s2 = u0->depends[i][1];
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
            if ((u1->resolved || !u1->visited) && (u2->resolved || !u2->visited)) {
                point_2d_t p1;
                point_2d_t p2;
                bool ok1 = calculate(table, s1, &p1);
                bool ok2 = calculate(table, s2, &p2);
                if (!ok1 || !ok2) {
                    continue;
                }
                if (type == IS_BETWEEN) {
                    u0->X[0] = (p1.x + p2.x) / 2;
                    u0->Y[0] = (p1.y + p2.y) / 2;
                }
                else /* if (type == IS_BETWEEN_REV) */{
                    u0->X[0] = 2*p1.x - p2.x;
                    u0->Y[0] = 2*p1.y - p2.y;
                }
                u0->resolved = true;
                *p = (point_2d_t) { .x = u0->X[0], .y = u0->Y[0] };
                return true;
            }
        }
    }
    return false;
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

    char *target = "X";

    point_2d_t p;
    if (calculate(table, target, &p)) {
        printf("%s = %lld,%lld\n", target, p.x, p.y);
    }
    else {
        fprintf(stderr, "Could not resolve %s\n", target);
        exit(EXIT_FAILURE);
    }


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
