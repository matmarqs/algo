#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>
#include <math.h> // sqrt
#include <assert.h> // assert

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
int global_N;
int light_next = -1;

int src[3][2] = {{-1,-1}, {-1,-1}, {-1,-1}};  // coords for IDs 1,2,3
int p2026[2] = {-1,-1};                       // coord for ID 2026

typedef long long ll;

void add_connection(int u, int v) {
    lights[u].connections[lights[u].order++] = v;
    lights[v].connections[lights[v].order++] = u;
}

/*
  def coord(k, N):
  if 0 <= k <= N-1:
  return (0,k)
  if N-1 < k <= 2*(N-1):
  return (k-(N-1), N-1)
  if 2*(N-1) < k <= 3*(N-1):
  return (N-1, 3*(N-1)-k);
  if 3*(N-1) < k < 4*(N-1):
  return (4*(N-1)-k, 0)
  if k >= 4*(N-1):
  return (1,1) + coord(k-4*(N-1),N-2)
*/

int coord_x(int k, int N) {
    assert(N % 2 == 1);
    assert(k < N*N);
    if (0 <= k && k <= N-1) {
        return 0;
    }
    if (N-1 < k && k <= 2*(N-1)) {
        return k-(N-1);
    }
    if (2*(N-1) < k && k <= 3*(N-1)) {
        return N-1;
    }
    if (3*(N-1) < k && k < 4*(N-1)) {
        return 4*(N-1)-k;
    }
    if (k >= 4*(N-1)) {
        return 1 + coord_x(k-4*(N-1), N-2);
    }
    return -1;
}

int coord_y(int k, int N) {
    assert(N % 2 == 1);
    assert(k < N*N);
    if (0 <= k && k <= N-1) {
        return k;
    }
    if (N-1 < k && k <= 2*(N-1)) {
        return N-1;
    }
    if (2*(N-1) < k && k <= 3*(N-1)) {
        return 3*(N-1)-k;
    }
    if (3*(N-1) < k && k < 4*(N-1)) {
        return 0;
    }
    if (k >= 4*(N-1)) {
        return 1 + coord_y(k-4*(N-1), N-2);
    }
    return -1;
}

void verify_coord_print(int id, int steps) {
    if (id == 1 || id == 2 || id == 3) {
        src[id-1][0] = coord_x(steps, global_N);
        src[id-1][1] = coord_y(steps, global_N);
        printf("coord(id=%d) = %d,%d\n", id, coord_x(steps, global_N), coord_y(steps, global_N));
    }
    else if (id == 2026) {
        p2026[0] = coord_x(steps, global_N);
        p2026[1] = coord_y(steps, global_N);
        printf("coord(id=%d) = %d,%d\n", id, coord_x(steps, global_N), coord_y(steps, global_N));
    }
}

bool
solve(int *pN, Light_t lights[SIZE], int *light_start, int *num_steps)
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
            verify_coord_print(prev_i, *num_steps);
            // Check if curr_i has order 3, because we need to go through the 4 borders
            int curr_i = 0;
            if (turns == 0 && light_next != -1) {
                curr_i = light_next;
            }
            else {
                for (int i = 0; i < prev->order; i++) {
                    if (lights[prev->connections[i]].order == 3) {
                        curr_i = prev->connections[i];
                        break;
                    }
                }
            }
            //printf("curr_i = %d\n", curr_i);
            lights[prev_i].order = -2;  // already processed corner will have order -2
            Light_t *curr = &lights[curr_i];
            *num_steps += 1;
            verify_coord_print(curr_i, *num_steps);
            bool first_inner = true;
            bool second_inner = true;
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
                            if (turns == 0 && second_inner) {
                                light_next = neigh_i;
                                second_inner = false;
                            }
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
                    verify_coord_print(curr_i, *num_steps + 1);
                }
                *num_steps += 1;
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

void find_2026_coords() {
    int target[3][2] = {{47,30}, {29,59}, {56,35}};

    int mats[8][2][2] = {
        {{ 1, 0}, {0, 1}},   // identity            (i,j) -> ( i,  j)
        {{-1, 0}, {0, 1}},   // reflect vertical    (i,j) -> (-i,  j)
        {{ 1, 0}, {0,-1}},   // reflect horizontal  (i,j) -> ( i, -j)
        {{-1, 0}, {0,-1}},   // rotate 180          (i,j) -> (-i, -j)
        {{ 0, 1}, { 1,0}},   // main diagonal       (i,j) -> ( j,  i)
        {{ 0,-1}, { 1,0}},   // rotate 90° CCW      (i,j) -> (-j,  i)
        {{ 0, 1}, {-1,0}},   // rotate 90° CW       (i,j) -> ( j, -i)
        {{ 0,-1}, {-1,0}},   // anti-diagonal       (i,j) -> (-j, -i)
    };

    for (int m = 0; m < 8; m++) {
        int a = mats[m][0][0], b = mats[m][0][1];
        int c = mats[m][1][0], d = mats[m][1][1];

        int tx = target[0][0] - (a*src[0][0] + b*src[0][1]);
        int ty = target[0][1] - (c*src[0][0] + d*src[0][1]);

        int ok = 1;
        for (int k = 1; k < 3; k++) {
            int X = a*src[k][0] + b*src[k][1] + tx;
            int Y = c*src[k][0] + d*src[k][1] + ty;
            if (X != target[k][0] || Y != target[k][1]) {
                ok = 0;
                break;
            }
        }

        if (ok) {
            int X = a*p2026[0] + b*p2026[1] + tx;
            int Y = c*p2026[0] + d*p2026[1] + ty;
            printf("ID 2026 -> %d,%d\n", X, Y);
            break;
        }
    }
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
    global_N = N;

    bool done = false;
    int num_steps = 0;
    while (!done) {
        done = solve(&N, lights, &light_start, &num_steps);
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
    //printf("num_steps = %d\n", num_steps+9);

    printf("middle_element = %d\n", global_final_answer);
    find_2026_coords(N);

    return 0;
}
