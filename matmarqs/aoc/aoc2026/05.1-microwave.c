#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <stdbool.h>
#include <ctype.h>

#include "utils.h"
IMPLEMENT_UTILS();

#define SIZE 60
char buffer[SIZE] = { 0 };
#define MAX_BUTTONS 10 // max number of available buttons
#define SIZE_BUTTON 7  // max size of a button string, ex: "[bksp]\0"
char buttons[MAX_BUTTONS][SIZE_BUTTON] = { 0 };
#define MAX_DISPLAY 40
bool number_reached[1000] = { true, 0 }; // 0 is already reached by default

typedef long long ll;

void apply_op(char op[SIZE_BUTTON], char display[MAX_DISPLAY]) {
    int n = atoi(display);
    if (op[1] == '*' && isdigit(op[2])) {
        // [*A]
        int A = op[2] - '0';
        snprintf(display, MAX_DISPLAY, "%d", n * A);
    }
    else if (op[1] == '/' && isdigit(op[2])) {
        // [/A]
        int A = op[2] - '0';
        snprintf(display, MAX_DISPLAY, "%d", n / A);
    }
    else if (op[2] == '-' && op[3] == '>' && isdigit(op[1]) && isdigit(op[4])) {
        // [A->B]
        char A = op[1];
        char B = op[4];
        for (int i = 0; display[i] != '\0'; i++) {
            if (display[i] == A) {
                display[i] = B;
            }
        }
    }
    else if (op[1] == 'o' && op[2] == 'c' && op[3] == 't') {
        // [oct]
        snprintf(display, MAX_DISPLAY, "%o", n);
    }
    else if (op[1] == 'b' && op[2] == 'k' && op[3] == 's' && op[4] == 'p') {
        snprintf(display, MAX_DISPLAY, "%d", n / 10);
    }
    else if (isdigit(op[1])) {
        // [A]
        int A = op[1] - '0';
        snprintf(display, MAX_DISPLAY, "%d", 10 * n + A);
    }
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

    // read the whole file into the buffer
    fread(buffer, sizeof(char), SIZE, fp);

    // the logic below is basically a split
    int b = 0;
    int k = 0; // button char index
    int i = 0;
    while (i < SIZE && buffer[i]) {
        if (!isspace(buffer[i])) {
            buttons[b][k++] = buffer[i];
            i++;
        }
        else {
            while (isspace(buffer[i])) {
                i++;
            }
            buttons[b][k] = '\0'; // null-terminated string on each button
            k = 0;
            // new button
            b++;
        }
    }

    int total = 0;

    // 1 op
    for (int op1 = 0; op1 < b; op1++) {
        char display[MAX_DISPLAY] = { '0', 0 };
        apply_op(buttons[op1], display);
        int n = atoi(display);
        if (!number_reached[n]) {
            total += n;
            number_reached[n] = true;
        }
    }

    // 2 ops
    for (int op1 = 0; op1 < b; op1++) {
        for (int op2 = 0; op2 < b; op2++) {
            char display[MAX_DISPLAY] = { '0', 0 };
            apply_op(buttons[op1], display);
            apply_op(buttons[op2], display);
            int n = atoi(display);
            if (!number_reached[n]) {
                total += n;
                number_reached[n] = true;
            }
        }
    }
    
    // 3 ops
    for (int op1 = 0; op1 < b; op1++) {
        for (int op2 = 0; op2 < b; op2++) {
            for (int op3 = 0; op3 < b; op3++) {
                char display[MAX_DISPLAY] = { '0', 0 };
                apply_op(buttons[op1], display);
                apply_op(buttons[op2], display);
                apply_op(buttons[op3], display);
                int n = atoi(display);
                if (!number_reached[n]) {
                    total += n;
                    number_reached[n] = true;
                }
            }
        }
    }

    printf("%d\n", total);
    
    fclose(fp);
    return 0;
}
