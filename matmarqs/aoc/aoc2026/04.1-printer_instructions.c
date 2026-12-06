#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>

#include "utils.h"
IMPLEMENT_UTILS();

#define SIZE 8

typedef long long ll;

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

    int total = 0;

    char *line = NULL;
    size_t size = 0;
    int N = 0;
    int nread = -1;
    while ((nread = getline(&line, &size, fp)) != -1) {
        N = nread - 1;  // N is at most 8
        // we want the minimum value of b 
        // we already know that b = N satisfies
        int b = 0;
        bool win = false;
        while (!win && b < N) {
        beginning:
            b++;
            // roygbv
            char arr[SIZE] = { 0 };
            // a = qb + r, 0 <= r < b
            for (int r = 0; r < b; r++) {
                int a = 0;
                for (int q = 0; (a = q*b + r) < N; q++) {
                    if (!arr[r]) {
                        arr[r] = line[a];
                    }
                    else if (arr[r] == line[a]) {
                        ;
                    }
                    else /*if (arr[r] != line[a])*/ {
                        if (line[a] == '?') {
                            ;
                        }
                        else if (arr[r] == '?') {
                            arr[r] = line[a];
                        }
                        else {
                            // this value of b is bad
                            goto beginning;
                        }
                    }
                }
            }
            // we passed all values of q and r, win!!!
            win = true;
        }
        //printf("Case: %s", line);
        //printf("b = %d\n", b);
        total += b;
    }
    free(line);

    printf("%d\n", total);
    return 0;
}
