#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>

#include "utils.h"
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
solve(int *N, Light_t lights[SIZE], Stack_t *two, Stack_t *three, Stack_t *four)
{
    if (*N == 3) {
        global_final_answer = stack_peek(four);
        return true;
    }
    else if (N > 3 && (N % 2 == 1)) {
        while (!stack_is_empty(two)) {
            int prev = stack_pop(two);
            int curr = lights[prev].connections[1];
            lights[prev].order--;
            while (lights[curr].order == 3) {
                lights
                for (int v = 0; v < lights[curr].order; v++) {
                }
            }
        }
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

    Stack_t *two = stack_create(SIZE);
    Stack_t *three = stack_create(SIZE);
    Stack_t *four = stack_create(SIZE);

    int N = 0;
    for (int i = 0; i < SIZE; i++) {
        if (lights[i].order)
            N++;
        if (lights[i].order == 2) {
            stack_push(two, i);
        }
        else if (lights[i].order == 3) {
            stack_push(three, i);
        }
        else if (lights[i].order == 4) {
            stack_push(four, i);
        }
    }

    bool done = false;
    while (!done) {
        done = solve(&N, lights, two, three, four);
    }

    printf("%d\n", global_final_answer);

    stack_free(two);
    stack_free(three);
    stack_free(four);
    return 0;
}
