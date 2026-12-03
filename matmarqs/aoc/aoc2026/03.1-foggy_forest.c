#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>

#define SIZE 141
static bool map[SIZE][SIZE];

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

    int trees[N];  // holds indices that have trees
    int count = 0;
    for (int i = 0; i < N; i++) {
	int k = 0;
	for (int j = 0; j < N; j++) {
	    if (map[i][j]) {
		trees[k++] = j;
	    }
	}

	for (int i1 = 0; i1 < k; i1++) {
	    for (int i2 = i1 + 1; i2 < k; i2++) {
		int t1 = trees[i1];
		int t2 = trees[i2];

		/* we test for the following square:
		   i,t1 --------------- i,t2
		    |                    |
		   i+t2-t1,t1 --- i+t2-t1,t2
		*/
		int p = i + t2 - t1;
		if (p < N) {
		    if (map[p][t1] && map[p][t2]) {
			count++;
		    }
		}
	    }
	}
    }

    printf("%d\n", count);
    return 0;
}
