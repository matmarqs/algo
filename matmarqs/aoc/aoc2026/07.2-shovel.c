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

// There are 916 different variables in the input file
char *global_lookup[1000] = { 0 };
int global_matrix[1000][1000] = { 0 };
int global_target[1000][2] = { 0 };
int global_num_vars = 0; // number of variables added to the hash table
int global_eq = 0; // index of equations

typedef enum {
    IS_AT,          // ABC = (X, Y)
    IS_BETWEEN,     // ABC = (DEF + GHI) / 2
    IS_FROM,        // ABC = DEF + (X, Y)
} depend_type_t;

#include "hashmap.h"
INT_STR_HASH_FUNCS();
DEFINE_HASHMAP(HashTable_t, hash, char *, int);
IMPLEMENT_HASHMAP(HashTable_t, hash, char *, int, str_hash, str_equals);

void hash_add_entry(HashTable_t *table,
                    char *ABC, char *DEF, char *GHI,
                    depend_type_t type, int X, int Y) {
    int abc = -1, def = -1, ghi = -1;
    char *s = NULL;
    if (ABC != NULL && !hash_get(table, ABC, NULL, &abc)) {
        abc = global_num_vars;
        s = strdup(ABC);
        hash_set(table, s, abc);
        global_lookup[abc] = s;
        global_num_vars++;
    }
    if (DEF != NULL && !hash_get(table, DEF, NULL, &def)) {
        def = global_num_vars;
        s = strdup(DEF);
        hash_set(table, s, def);
        global_lookup[def] = s;
        global_num_vars++;
    }
    if (GHI != NULL && !hash_get(table, GHI, NULL, &ghi)) {
        ghi = global_num_vars;
        s = strdup(GHI);
        hash_set(table, s, ghi);
        global_lookup[ghi] = s;
        global_num_vars++;
    }

    if (type == IS_AT) {
        global_matrix[global_eq][abc] = 1;
        global_target[global_eq][0] = X;
        global_target[global_eq][1] = Y;
    }
    else if (type == IS_FROM) {
        global_matrix[global_eq][abc] = 1;
        global_matrix[global_eq][def] = -1;
        global_target[global_eq][0] = X;
        global_target[global_eq][1] = Y;
    }
    else /* if (type == IS_BETWEEN) */ {
        global_matrix[global_eq][abc] = 2;
        global_matrix[global_eq][def] = -1;
        global_matrix[global_eq][ghi] = -1;
        global_target[global_eq][0] = 0;
        global_target[global_eq][1] = 0;
    }

    global_eq++;
}

void process_line(char *line, HashTable_t *table) {
    char ABC[10] = { 0 };
    char DEF[10] = { 0 };
    char GHI[10] = { 0 };
    int X, Y;
    if (strstr(line, " is at ")) {
        // ABC is at X,Y
        sscanf(line, "%s is at %d,%d", ABC, &X, &Y);
        hash_add_entry(table, ABC, NULL, NULL, IS_AT, X, Y);
        return;
    }
    else if (strstr(line, " is between ")) {
        // ABC is between DEF and GHI
        sscanf(line, "%s is between %s and %s", ABC, DEF, GHI);
        hash_add_entry(table, ABC, DEF, GHI, IS_BETWEEN, 0, 0);
    }
    else if (strstr(line, " is ")) {
        // ABC is X,Y from DEF
        sscanf(line, "%s is %d,%d from %s", ABC, &X, &Y, DEF);
        hash_add_entry(table, ABC, DEF, NULL, IS_FROM, X, Y);
    }
    else {
        fprintf(stderr, "Unrecognized statement: %s", line);
        exit(EXIT_FAILURE);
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

    //char *target = "SHOVEL";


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
      :          A  B  C  D  E  F  G  H SHOVEL
      A:      [  1  0  0  0  0  0  0  0  0 ] = [ 10606, 13707 ]
      B:      [ -1  1  0  0  0  0  0  0  0 ] = [    17,  -161 ]
      C:      [  0  0  1 -1  0  0  0  0  0 ] = [   -91,    60 ]
      D:      [  0 -1  0  2 -1  0  0  0  0 ] = [     0,     0 ]
      E:      [  0  0  0  0  1  0  0  0  0 ] = [ 10379, 13888 ]
      F:      [  0  0  0  0  0  1  0  0  0 ] = [  9960, 13817 ]
      G:      [  0  0  0  0  0  0  1 -1  0 ] = [     0,     0 ]
      H:      [      esta linha deve ser desconsiderada       ]
      SHOVEL: [  0  0 -1  0  0 -1  0  0  2 ] = [     0,     0 ]
    */

    return 0;
}
