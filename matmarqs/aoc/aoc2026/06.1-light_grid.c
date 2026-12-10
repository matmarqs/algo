#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>
#include <math.h> // sqrt

#include "utils.h"
#include "stack.h"
IMPLEMENT_UTILS();

DEFINE_STACK(int, stack, Stack_t);

#define SIZE 2027
typedef struct {
    int order;
    int connections[4];
} Light_t;
Light_t lights[SIZE] = { 0 };

int global_final_answer = 0;

typedef long long ll;

void add_connection(int u, int v) {
    lights[u].connections[lights[u].order++] = v;
    lights[v].connections[lights[v].order++] = u;
}

bool
solve(int *pN, Light_t lights[SIZE], int *light_start)
{
    int N = *pN;
    if (N == 3) {
        Light_t *corner = &lights[*light_start];
        Light_t *border = &lights[corner->connections[0]];
        for (int v = 0; v < 3; v++) {
            int inner_i = border->connections[v];
            Light_t *inner = &lights[inner_i];
            if (inner->order == 4) {
                global_final_answer = inner_i;
                return true;
            }
        }
        fprintf(stderr, "The answer was not found, what the fuck?\n");
        exit(EXIT_FAILURE);
        return true;
    }
    else if (N > 3 && (N % 2 == 1)) {
        int new_two[4] = { 0 };
        int ntwo = 0;
        int turns = 0;
        int start_i = *light_start;
        while (turns < 4) {
            int prev_i = start_i;
            Light_t *prev = &lights[prev_i];
            // Check if curr_i has order 3, because we need to go through the 4 borders
            int curr_i = 0;
            for (int i = 0; i < prev->order; i++) {
                if (lights[prev->connections[i]].order == 3) {
                    curr_i = prev->connections[i];
                    break;
                }
            }
            lights[prev_i].order = -2;  // already processed corner will have order -2
            Light_t *curr = &lights[curr_i];
            bool first_inner = true;
            bool stop = false;
            int n_middle = 0;
            while (!stop) {
                stop = true;
                curr->order = -3;  // already processed border will have order -3
                int next_i = -1;
                Light_t *next = NULL;
                for (int v = 0; v < 3; v++) {
                    // neighbor will have order 2, 3 or 4
                    // 2: it was the prev
                    // 3: the next one on the border
                    // 4: the inner one
                    int neigh_i = curr->connections[v];
                    Light_t *neighbor = &lights[neigh_i];
                    if (abs(neighbor->order) == 2 && neigh_i != prev_i) {
                        turns++;
                        //printf("%d -> %d\n", start_i, neigh_i);
                        start_i = neigh_i;
                    }
                    else if (neighbor->order == 3) {
                        stop = false;
                        next = neighbor;
                        next_i = neigh_i;
                    }
                    else if (neighbor->order == 4) {
                        if (first_inner) {
                            // the first inner will be the inner corner
                            // it will go on the 'two' stack
                            new_two[ntwo++] = neigh_i;
                            first_inner = false;
                        }
                        else {
                            // We only do this for the N-4 middle border elements
                            if (n_middle < N - 4) {
                                // the other inners we remove the connection to have order 3
                                // remove connection of neighbor to current
                                int target_k = -1;
                                for (int k = 0; k < 4; k++) {
                                    if (neighbor->connections[k] == curr_i) {
                                        target_k = k;
                                        break;
                                    }
                                }
                                for (int k = target_k + 1; k < 4; k++) {
                                    neighbor->connections[k-1] = neighbor->connections[k];
                                }
                                neighbor->order--;
                                n_middle++;
                            }
                        }
                    }
                }
                if (next) {
                    prev_i = curr_i;
                    prev = curr;
                    curr_i = next_i;
                    curr = next;
                }
            }
        }
        // sanity check
        if (ntwo != 4) {
            fprintf(stderr, "For some reason there are not 4 inner corners\n");
            exit(EXIT_FAILURE);
        }
        // post-process on new_two and 'two' stack
        for (int i = 0; i < 4; i++) {
            int k = 0;
            for (int v = 0; v < 4; v++) {
                if (lights[lights[new_two[i]].connections[v]].order == 3) {
                    lights[new_two[i]].connections[k++] = lights[new_two[i]].connections[v];
                }
            }
            lights[new_two[i]].order = 2;
        }
        *pN = N - 2;
        *light_start = new_two[0];
    }
    else if (N % 2 == 0) {
        fprintf(stderr, "N cannot be even\n");
        exit(EXIT_FAILURE);
    }
    else /* if (N < 2) */ {
        fprintf(stderr, "Not implemented for N < 2\n");
        exit(EXIT_FAILURE);
    }
    return false;
}

int main(int argc, char *argv[]) {
    FILE *fp;
    if (argc == 1) {
        fprintf(stderr, "Waiting for standard input...\n");
        fp = stdin;
    }
    else if (argc == 2) {
        fp = fopen(argv[1], "rb");
        if (!fp) {
            perror("fopen");
            return EXIT_FAILURE;
        }
    }
    else {
        fprintf(stderr, "Usage: %s [file-or-stdin]\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *line = NULL;
    size_t size = 0;
    int nread = -1;
    while ((nread = getline(&line, &size, fp)) != -1) {
        int count = 0; // at most 3
        for (int i = 0; i < nread; i++) {
            if (line[i] == ',') {
                count++;
            }
        }
        int n = 0;
        int a[4] = { 0 };
        switch (count) {
        case 0:
            sscanf(line, "%d-%d", &n, &(a[0]));
            add_connection(n, a[0]);
            break;
        case 1:
            sscanf(line, "%d-%d,%d", &n, &(a[0]), &(a[1]));
            add_connection(n, a[0]);
            add_connection(n, a[1]);
            break;
        case 2:
            sscanf(line, "%d-%d,%d,%d", &n, &(a[0]), &(a[1]), &(a[2]));
            add_connection(n, a[0]);
            add_connection(n, a[1]);
            add_connection(n, a[2]);
            break;
        case 3:
            sscanf(line, "%d-%d,%d,%d,%d", &n, &(a[0]), &(a[1]), &(a[2]), &(a[3]));
            add_connection(n, a[0]);
            add_connection(n, a[1]);
            add_connection(n, a[2]);
            add_connection(n, a[3]);
            break;
        default:
            break;
        }
    }
    free(line);

    int N = 0;
    int light_start = 0;
    for (int i = 0; i < SIZE; i++) {
        if (lights[i].order)
            N++;
        if (lights[i].order == 2) {
            light_start = i;
        }
    }
    N = (int) sqrt(N);

    bool done = false;
    while (!done) {
        done = solve(&N, lights, &light_start);
        /*
        printf("light_start = %d\n", light_start);
        for (int i = 1; i <= 25; i++) {
            Light_t l = lights[i];
            printf("lights[%d] = {.order=%d, .connections={%d,%d,%d,%d}}\n",
                   i, l.order,
                   l.connections[0], l.connections[1], l.connections[2], l.connections[3]);
        }
        */
    }

    printf("%d\n", global_final_answer);

    return 0;
}
