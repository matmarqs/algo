#ifndef __UTILS_AOC2026_H
#define __UTILS_AOC2026_H

#include <stdio.h>

#ifdef DEBUG
    #define DPRINTF(...) printf(__VA_ARGS__)
#else
    #define DPRINTF(...) ((void)0)
#endif

#define IMPLEMENT_UTILS()                                               \
    int modulo(int a, int b) {                                          \
        int result = a % b;                                             \
        return result >= 0 ? result : result + b;                       \
    }                                                                   \
                                                                        \
    int max(int a, int b) {                                             \
        return (a < b) ? b : a;                                         \
    }                                                                   \
                                                                        \
    FILE *get_input_file(int argc, char *argv[]) {                      \
        FILE *fp = NULL;                                                \
        if (argc == 1) {                                                \
            fprintf(stderr, "Waiting for standard input...\n");         \
            fp = stdin;                                                 \
        }                                                               \
        else if (argc == 2) {                                           \
            fp = fopen(argv[1], "rb");                                  \
            if (!fp) {                                                  \
                perror("fopen");                                        \
                exit(EXIT_FAILURE);                                     \
            }                                                           \
        }                                                               \
        else {                                                          \
            fprintf(stderr, "Usage: %s [file-or-stdin]\n", argv[0]);    \
            exit(EXIT_FAILURE);                                         \
        }                                                               \
        return fp;                                                      \
    }

#endif /* __UTILS_AOC2026_H*/
