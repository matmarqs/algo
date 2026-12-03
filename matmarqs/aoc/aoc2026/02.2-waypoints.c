#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>
#include "utils.h"

IMPLEMENT_UTILS();

#define SIZE 1020
static char buffer[SIZE];

typedef long long ll;

int convert(char c) {
    switch (c) {
    case 'r':
	return 0;
	break;
    case 'o':
	return 1;
	break;
    case 'y':
	return 2;
	break;
    case 'g':
	return 3;
	break;
    case 'b':
	return 4;
	break;
    case 'v':
	return 5;
	break;
    }
    fprintf(stderr, "%c is not roygbv", c);
    exit(EXIT_FAILURE);
    return -1;
}

int travel(int f, int t) {
    if (f < t)
	return t - f;
    else
	return 6 - (f - t);
}

int main(int argc, char *argv[]) {
    FILE *fp;
    if (argc == 1) {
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

    int nread = fread(buffer, sizeof(char), SIZE, fp);

    int roygbv[6] = { 0 };

    for (int i = 0; i < nread - 1; i++) {
	roygbv[convert(buffer[i])]++;
    }

    ll dist = 0;
    int curr = 0;		/* starts at 'r' */
    int done = false;
    while (!done) {
    start_loop:
	for (int i = 0; i < 6; i++) {
	    int target = modulo(curr - i, 6);
	    if (roygbv[target] > 0) {
		if (target == curr) {
		    dist += 6 * roygbv[curr];
		    roygbv[curr] = 0;
		}
		else {
		    dist += travel(curr, target);
		    roygbv[target]--;
		    curr = target;
		    goto start_loop;
		}
	    }
	}
	done = true;
    }

    printf("%lld\n", dist);
    return 0;
}
