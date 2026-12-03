#include <stdio.h>
#include <stdlib.h>

typedef long long ll;

#define SIZE 1001
static int count[SIZE] = { 0 };

int main(int argc, char *argv[]) {
    if (argc != 2) {
	fprintf(stderr, "Usage: %s <file>\n", argv[0]);
	return EXIT_FAILURE;
    }
    FILE *f = fopen(argv[1], "r");
    if (!f) {
	perror("fopen");
	return EXIT_FAILURE;
    }

    int x;
    while (fscanf(f, "%d", &x) >= 1) {
	count[x] += 1;
    }

    int fst = 0;
    int snd = 0;
    int thr = 0;
    for (int i = 0; i < SIZE; i++) {
	if (count[fst] < count[i]) {
	    thr = snd;
	    snd = fst;
	    fst = i;
	    continue;
	}
	if (count[snd] < count[i]) {
	    thr = snd;
	    snd = i;
	    continue;
	}
	if (count[thr] < count[i]) {
	    thr = i;
	    continue;
	}
    }

    long long result = ((ll) fst) * ((ll) snd) * ((ll) thr);
    printf("%lld\n", result);
}
