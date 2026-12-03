#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>

#include "utils.h"
IMPLEMENT_UTILS();

#define SIZE 141
static bool map[SIZE][SIZE];

typedef long long ll;

bool there_is_rotated_square(int i0, int j0, int l, int p) {
    if (p < 0 || p > l-2) {
	fprintf(stderr, "We just need to walk l-2 steps\n");
	exit(EXIT_FAILURE);
    }
    /*
           i0,j0 --------- i0,j0+l-1
             |               |
             |               |
       i0+l-1,j0 ----- i0+l-1,j0+l-1
    */
    int i1 = i0, j1 = j0+p;
    int i2 = i0+p, j2 = j0+l-1;
    int i3 = i0+l-1, j3 = j0+l-1-p;
    int i4 = i0+l-1-p, j4 = j0;
    return map[i1][j1] && map[i2][j2] && map[i3][j3] && map[i4][j4];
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
    int N = 0;
    int i = 0;
    int nread;
    while ((nread = getline(&line, &size, fp)) != -1) {
	N = nread - 1;
	for (int j = 0; j < N; j++) {
	    map[i][j] = (line[j] == '#') ? true : false;
	}
	i++;
    }
    free(line);

    /* // test the input
    for (int i = 0; i < N; i++) {
	for (int j = 0; j < N; j++) {
	    if (map[i][j])
		putchar('#');
	    else
		putchar('.');
	}
	putchar('\n');
    }
    putchar('\n');
    */

    ll count = 0;
    for (int i0 = 0; i0 < N; i0++) {
	for (int j0 = 0; j0 < N; j0++) {
	    int max_l = N - max(i0, j0);
	    // l is the square length
	    // to cover all rotations we need to walk (l - 2) steps
	    for (int l = 2; l <= max_l; l++) {
		for (int p = 0; p <= l-2; p++) {
		    if (there_is_rotated_square(i0, j0, l, p))
			count++;
		}
	    }
	}
    }

    printf("%lld\n", count);
    return 0;
}
