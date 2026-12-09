#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>
#include <math.h> // sqrt
#include <assert.h> // assert
#include <string.h> // strstr

//#define DEBUG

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

typedef struct {
    bool resolved;
    char *depends[2];
    int X;
    int Y;
    depend_type_t depend_type;
} entry_t;

#include "hashmap.h"
INT_STR_HASH_FUNCS();
DEFINE_HASHMAP(HashTable_t, hash, char *, entry_t *);
IMPLEMENT_HASHMAP(HashTable_t, hash, char *, entry_t *, str_hash, str_equals);

void process_line(char *line, HashTable_t *table) {
    // Possibilities:
    // ABC is at X,Y
    // ABC is between DEF and GHI
    // ABC is X,Y from DEF
    ///////////char *state = NULL;
    if (strstr(line, " is at ")) {
        // ABC is at X,Y
        char ABC[10] = { 0 };
        int X, Y;
        sscanf(line, "%s is at %d,%d", ABC, &X, &Y);
        entry_t *entry = malloc(sizeof(entry_t));
        *entry = (entry_t) {
            .resolved = true,
            .depends = { NULL, NULL },
            .X = X,
            .Y = Y,
            .depend_type = IS_AT
        };
        hash_set(table, strdup(ABC), entry);
        DPRINTF(line);
        DPRINTF("\tABC = %s\n", ABC);
        DPRINTF("\tX = %d\n", X);
        DPRINTF("\tY = %d\n", Y);
        return;
    }
    else if (strstr(line, " is between ")) {
        // ABC is between DEF and GHI
        char ABC[10] = { 0 };
        char DEF[10] = { 0 };
        char GHI[10] = { 0 };
        sscanf(line, "%s is between %s and %s", ABC, DEF, GHI);
        entry_t *entry = malloc(sizeof(entry_t));
        *entry = (entry_t) {
            .resolved = false,
            .depends = { strdup(DEF), strdup(GHI) },
            .X = 0,
            .Y = 0,
            .depend_type = IS_BETWEEN
        };
        hash_set(table, strdup(ABC), entry);
        DPRINTF(line);
        DPRINTF("\tABC = %s\n", ABC);
        DPRINTF("\tDEF = %s\n", DEF);
        DPRINTF("\tGHI = %s\n", GHI);
    }
    else if (strstr(line, " is ")) {
        // ABC is X,Y from DEF
        char ABC[10] = { 0 };
        char DEF[10] = { 0 };
        int X, Y;
        sscanf(line, "%s is %d,%d from %s", ABC, &X, &Y, DEF);
        entry_t *entry = malloc(sizeof(entry_t));
        *entry = (entry_t) {
            .resolved = false,
            .depends = { strdup(DEF), NULL },
            .X = X,
            .Y = Y,
            .depend_type = IS_FROM
        };
        hash_set(table, strdup(ABC), entry);
        DPRINTF(line);
        DPRINTF("\tABC = %s\n", ABC);
        DPRINTF("\tX = %d\n", X);
        DPRINTF("\tY = %d\n", Y);
        DPRINTF("\tDEF = %s\n", DEF);
    }
    else {
        fprintf(stderr, "Unrecognized statement: %s", line);
        exit(EXIT_FAILURE);
    }
}

point_2d_t calculate(HashTable_t *table, char *s0) {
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

    point_2d_t p = calculate(table, "SHOVEL");
    printf("SHOVEL = %d,%d\n", p.x, p.y);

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
