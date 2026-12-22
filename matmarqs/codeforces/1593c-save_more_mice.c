#include <stdio.h>
#include <stdlib.h> /* malloc, qsort */

int cmpint(const void *a, const void *b);
int solve(int *x, int n, int k);
void shuffle(int *arr, int n);

int x[400000];

int main() {
    int t;
    scanf("%d", &t);
    for ( ; t > 0; t--) {
        int n, k;
        /* the quantity of input */
        scanf("%d%d", &n, &k);

        /* getting input array */
        for (int i = 0; i < k; i++)
            scanf("%d", &x[i]);

        /* eliminar o pior caso do qsort */
        shuffle(x, k);
        /* sorting the array and solving the problem */
        qsort(x, k, sizeof(int), cmpint); /* O(k log(k)) */
        int m = solve(x, n, k); /* O(k) */
        printf("%d\n", m);
    }
}

/* Ideia do Gemini: Fisher-Yates shuffle para eliminar o pior caso O(k^2) do qsort */
/* A minha solução já é a melhor, o problema é que o qsort da C glibc é O(k^2) no pior caso */
void shuffle(int *arr, int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = ((unsigned int)rand() << 15 ^ rand()) % (i + 1);
        int tmp = arr[i];
        arr[i] = arr[j];
        arr[j] = tmp;
    }
}

/* compare two integers: -1 if a < b, 0 if a = b, 1 if a > b */
/* the declaration of the function has to be in this form */
/* "const void" because qsort from <stdlib.h> requires it */
int cmpint(const void *a, const void *b) {
    return *((int *)a) - *((int *)b);
}

/* solve the problem and returns the number m of saved mice */
/* it assumes that the array x is already sorted */
/* solve(x, n, k) is O(k) on worst-case */
int solve(int *mice_pos, int n, int k) {
    int cat = 0;    /* position of cat */
    int m = 0; /* number of saved mice */
    int i = k-1; /* i is the index of rightmost mouse */

    /* always move the rightmost mouse */
    do {
        int inc = n - mice_pos[i];
        mice_pos[i] = n;
        m++;
        cat += inc;
        i--;
    } while (i >= 0 && mice_pos[i] > cat);

    return m;
}
