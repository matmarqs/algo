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
bool number_reached[10000] = { 0 }; // true if number was reached, false if not
int stack[10000]; // dynamic programming, reached numbers are pushed into the stack

typedef long long ll;

int apply_op(char op[SIZE_BUTTON], int n) {
    int new_n = n;
    if (op[1] == '*' && isdigit(op[2])) {
        // [*A]
        int A = op[2] - '0';
        new_n =  n * A;
    }
    else if (op[1] == '/' && isdigit(op[2])) {
        // [/A]
        int A = op[2] - '0';
        new_n = n / A;
    }
    else if (op[2] == '-' && op[3] == '>' && isdigit(op[1]) && isdigit(op[4])) {
        // [A->B]
        char temporary[MAX_DISPLAY] = { 0 };
        char A = op[1];
        char B = op[4];
        snprintf(temporary, MAX_DISPLAY, "%d", n);
        for (int i = 0; temporary[i] != '\0'; i++) {
            if (temporary[i] == A) {
                temporary[i] = B;
            }
        }
        new_n = atoi(temporary);
    }
    else if (op[1] == 'o' && op[2] == 'c' && op[3] == 't') {
        // [oct]
        char temporary[MAX_DISPLAY] = { 0 };
        snprintf(temporary, MAX_DISPLAY, "%o", n);
        new_n = atoi(temporary);
    }
    else if (op[1] == 'b' && op[2] == 'k' && op[3] == 's' && op[4] == 'p') {
        new_n = n / 10;
    }
    else /* if (isdigit(op[1])) */ {
        // [A]
        int A = op[1] - '0';
        new_n = 10 * n + A;
    }
    
    if (new_n > 9999) {
        return n;
    }
    return new_n;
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

    ll total = 0;
    int top = -1; // top of the stack index
    stack[++top] = 0; // push 0 to the stack
    number_reached[0] = true;

    while (top >= 0) { // while stack is not empty
        int n = stack[top--]; // pop the element
        total += n;
        for (int op = 0; op < b; op++) {
            int new_n = apply_op(buttons[op], n);
            if (!number_reached[new_n]) {
                stack[++top] = new_n; // push to the stack
                number_reached[new_n] = true; // mark the number as reached
            }
        }
    }

    printf("%lld\n", total);
    
    fclose(fp);
    return 0;
}
