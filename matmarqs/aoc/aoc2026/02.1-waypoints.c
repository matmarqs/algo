#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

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

int travel(char from, char to) {
    // roygbv
    // 0 <= f, t <= 5
    int f = convert(from);
    int t = convert(to);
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

    char curr = 'r';
    ll dist = 0;
    for (int i = 0; i < nread - 1; i++) {
	char c = buffer[i];
	dist += travel(curr, c);
	curr = c;
    }

    printf("%lld\n", dist);
    return 0;
}
