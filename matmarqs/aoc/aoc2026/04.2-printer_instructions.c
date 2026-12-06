#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>

#include "utils.h"
IMPLEMENT_UTILS();

#define SIZE 24000
char buffer[SIZE] = { 0 };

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

    // read the whole file into the buffer
    fread(buffer, sizeof(char), SIZE, fp);

    // strips all '\n' from buffer
    int i = 0;
    int j = 0;
    while (i < SIZE && buffer[i]) {
        if (buffer[i] != '\n') {
            buffer[j++] = buffer[i];
        }
        i++;
    }
    buffer[j] = '\0';

    int total = 0;

    int N = j;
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
                    arr[r] = buffer[a];
                }
                else if (arr[r] == buffer[a]) {
                    ;
                }
                else /*if (arr[r] != buffer[a])*/ {
                    if (buffer[a] == '?') {
                        ;
                    }
                    else if (arr[r] == '?') {
                        arr[r] = buffer[a];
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
    //printf("Case: %s", buffer);
    //printf("b = %d\n", b);
    total += b;

    printf("%d\n", total);
    
    fclose(fp);
    return 0;
}
