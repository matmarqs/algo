#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>
#include <math.h> // sqrt
#include <assert.h> // assert
#include <string.h> // strstr

#define DEBUG 1

#include "utils.h"
IMPLEMENT_UTILS();

#include "double.h"

typedef struct {
    bool solved;
    double x;
    double y;
} solution_t;

// There are 916 different variables in the input file
#define MAX_M_N 1000
char *global_lookup[MAX_M_N] = { 0 };
double global_matrix[MAX_M_N][MAX_M_N] = { 0 };
double global_target[MAX_M_N][2] = { 0 };
solution_t global_solution[MAX_M_N] = { 0 };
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

double **gauss_elim_2(double matrix[][MAX_M_N], int m, int n, int *rank) {
    // matrix is the augmented matrix m x (n + 2)
    // M should reflect that
    double **M = (double **) malloc(sizeof(double *) * m);
    for (int i = 0; i < m; i++) {
        M[i] = matrix[i];
    }

    // pivot indices
    int i0 = 0; // pivot row
    int j0 = 0; // pivot column

    int num_pivots = 0;
    while (i0 < m && j0 < n) {
        // i_max = argmax_{i=i0,...,m-1} ( | M[i][j0] | )
        int i_max = i0;
        for (int i = i0; i < m; i++) {
            if (double_abs(M[i][j0]) > double_abs(M[i_max][j0])) {
                i_max = i;
            }
        }

        if (double_is_zero(M[i_max][j0])) {
            // there is no pivot in this column, all zeroes
            j0++;
        }
        else {
            num_pivots++;
            // swap rows i_max and i0
            double *temp = M[i0];
            M[i0] = M[i_max];
            M[i_max] = temp;

            // iterate for lines below the current pivot
            for (int i = i0 + 1; i < m; i++) {
                if (!double_is_zero(M[i][j0])) {
                    double f = M[i][j0] / M[i0][j0];
                    // same column, for lines below the pivot, will be all zeroes
                    M[i][j0] = 0;
                    // subtract the pivot line * factor
                    for (int j = j0 + 1; j < n+2; j++) {
                        M[i][j] -= f * M[i0][j];
                    }
                }
            }
            // increase pivot row and column
            i0++;
            j0++;
        }
    }

    *rank = num_pivots;
    return M;
}

void solve_gaussed_system_2(double **M, int m, int n, int rank) {
    UNUSED(m);
    /* start at last line which there is a pivot (= rank-1) */
    for (int i_p = rank-1; i_p >= 0; i_p--) {
        // find the column of the pivot for this line
        int j_p = -1;
        for (int j = 0; j < n; j++) {
            if (!double_is_zero(M[i_p][j])) {
                j_p = j;
                break;
            }
        }
        if (j_p == -1) {
            fprintf(stderr, "solve_gaussed_system: No pivot found for i_p = %d\n", i_p);
            exit(EXIT_FAILURE);
        }
        double a[2] = { M[i_p][n], M[i_p][n+1] };
        bool solved = true;
        for (int j = j_p+1; j < n; j++) {
            if (!double_is_zero(M[i_p][j])) {
                if (global_solution[j].solved) {
                    a[0] -= M[i_p][j] * global_solution[j].x;
                    a[1] -= M[i_p][j] * global_solution[j].y;
                }
                else {
                    solved = false;
                    break;
                }
            }
        }
        if (solved) {
            global_solution[j_p].solved = true;
            global_solution[j_p].x = a[0] / M[i_p][j_p];
            global_solution[j_p].y = a[1] / M[i_p][j_p];
        }
    }
}

void print_solution_if_solved(HashTable_t *table, char *target) {
    int v = -1;
    if (!hash_get(table, target, NULL, &v)) {
        fprintf(stderr, "print_solution_if_solved: Could not get %s from hash table\n", target);
        return;
    }
    if (global_solution[v].solved) {
        printf("%s = %.1lf,%.1lf\n", target, global_solution[v].x, global_solution[v].y);
    }
    else {
        printf("%s = %s\n", target, "UNSOLVED");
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

    int m = global_eq; // num of lines
    int n = global_num_vars; // num of columns

    // make the global_matrix augmented
    for (int i = 0; i < m; i++) {
        global_matrix[i][n] = global_target[i][0];
        global_matrix[i][n+1] = global_target[i][1];
    }

    //printf("original system:\n");
    //dump_matrix_flat(global_matrix, m, n+2, "%.1lf");

    int rank = 0;
    double **M = gauss_elim_2(global_matrix, m, n, &rank);

    fprintf(stderr, "rank = %d\n", rank);
    //printf("after gauss elimination:\n");
    //dump_matrix_pointer(M, m, n+2, "%.1lf");

    solve_gaussed_system_2(M, m, n, rank);

    /*
    for (int v = 0; v < n; v++) {
        if (global_solution[v].solved) {
            printf("%s = %lf,%lf\n", global_lookup[v], global_solution[v].x, global_solution[v].y);
        }
        else {
            printf("%s = %s\n", global_lookup[v], "UNDETERMINED");
        }
    }
    */

    print_solution_if_solved(table, "SHOVEL");
    print_solution_if_solved(table, "X");

    free(M);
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

      :     A  B  C  D  E  G  H  S  F
      A: [  1  0  0  0  0  0  0  0  0 ] = [ 10606, 13707 ]
      B: [ -1  1  0  0  0  0  0  0  0 ] = [    17,  -161 ]
      C: [  0  0  1 -1  0  0  0  0  0 ] = [   -91,    60 ]
      E: [  0  0  0  0  1  0  0  0  0 ] = [ 10379, 13888 ]
      G: [  0  0  0  0  0  1 -1  0  0 ] = [     0,     0 ]
      S: [  0  0 -1  0  0 -0  0  2  1 ] = [     0,     0 ]
      F: [  0  0  0  0  0  0  0  0  1 ] = [  9960, 13817 ]
      D: [  0 -1  0  2 -1  0  0  0  0 ] = [     0,     0 ]
    */

    return 0;
}
