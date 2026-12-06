#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>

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
    int nread = 0;
    while ((nread = getline(&line, &size, fp)) != -1) {
        printf("%d\n", nread - 1);
    }
    free(line);

    return 0;
}
