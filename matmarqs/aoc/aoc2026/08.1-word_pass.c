#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h> // strstr

#include "utils.h"
IMPLEMENT_UTILS();

#define DEBUG 1

#define MAX_LEN 2000
char string[MAX_LEN];

void solve(char *seed, int pass_start, int pass_len) {
    int string_len = 0;
    int seed_len = strlen(seed);
    for (int i = 0; i < seed_len; i++) {
        string[i] = seed[i];
    }
    string_len = seed_len;

    int N = 1;
    while (string_len < pass_start + pass_len) {
        for (int n = 0; n < N; n++) {
            string[string_len + n] = string[2*N - 2 - n];
        }
        string_len += N;
        N++;
    }
}

int main(int argc, char *argv[]) {
    FILE *fp = get_input_file(argc, argv);

    char *line = NULL;
    size_t size = 0;
    // get seed
    char seed[10];
    getline(&line, &size, fp);
    sscanf(line, "Seed: %s", seed);
    // get password start
    int start;
    getline(&line, &size, fp);
    sscanf(line, "Password start: %d", &start);
    // get password length
    int length;
    getline(&line, &size, fp);
    sscanf(line, "Password length: %d", &length);
    free(line);

    solve(seed, start, length);

    printf("%.*s\n", length, string + (start - 1));

    return 0;
}
