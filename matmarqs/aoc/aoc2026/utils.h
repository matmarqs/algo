#ifndef __UTILS_AOC2026_H
#define __UTILS_AOC2026_H

// This file uses GNU extensions

#include <stdio.h>
#include <stddef.h>

#ifdef DEBUG
#define DPRINTF(...) printf(__VA_ARGS__)
#else
#define DPRINTF(...) ((void)0)
#endif

#define UNUSED(x) ((void) x)

#define IMPLEMENT_UTILS()                                               \
    int modulo(int a, int b) {                                          \
        int result = a % b;                                             \
        return result >= 0 ? result : result + b;                       \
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

/* ---- array length (real arrays only, not pointers) ---- */
#define len(a) (sizeof(a) / sizeof((a)[0]))

/* ---- min / max with single evaluation (GNU statement expressions) ---- */
#define max(a, b) ({ __typeof__(a) _a = (a); __typeof__(b) _b = (b); _a > _b ? _a : _b; })
#define min(a, b) ({ __typeof__(a) _a = (a); __typeof__(b) _b = (b); _a < _b ? _a : _b; })

/* ---- common tiny helpers ---- */
#define clamp(x, lo, hi)  min(max((x), (lo)), (hi))
#define swap(a, b)        do { __typeof__(a) _t = (a); (a) = (b); (b) = _t; } while (0)
#define sq(x)             ((x) * (x))

/* ---- pretty-printing helpers (fmt must be a string literal) ---- */
#define dump_array_flat(a, fmt) do {                                \
        int _n = len(a);                                            \
        for (int _i = 0; _i < _n; ++_i)                             \
            printf(fmt "%c", (a)[_i], (_i + 1 == _n) ? '\n' : ' '); \
    } while (0)

#define dump_matrix_flat(mat, m, n, fmt) do {                           \
        for (int _i = 0; _i < m; ++_i)                                  \
            for (int _j = 0; _j < n; ++_j)                              \
                printf(fmt "%c", (mat)[_i][_j], (_j + 1 == n) ? '\n' : ' '); \
    } while (0)

#define dump_matrix_pointer(a, m, n, fmt) do {                          \
        int _m = (int)(m), _n = (int)(n);                               \
        for (int _i = 0; _i < _m; ++_i)                                 \
            for (int _j = 0; _j < _n; ++_j)                             \
                printf(fmt "%c", (a)[_i][_j], (_j + 1 == _n) ? '\n' : ' '); \
    } while (0)

#endif /* __UTILS_AOC2026_H*/
