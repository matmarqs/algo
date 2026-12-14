#define _GNU_SOURCE  // getline is a GNU libc function

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <assert.h> // assert
#include <string.h> // strstr
#include <math.h> // sqrt

#define DEBUG 1
#include "utils.h"
IMPLEMENT_UTILS();

typedef long long ll;

char global_seed[10] = { 0 };
int global_seed_len = 0;

// for m >= 0, we have N >= 1 and 1 <= x <= N.
bool decomp_N_x(ll m, ll *N_pointer, ll *x_pointer) {
    // m = N*(N+1)/2 - x, 1 <= x <= N (unique decomposition)
    // -1 >= -x >= -N
    // N*(N+1)/2 - 1 >= N*(N+1)/2 - x >= N*(N+1)/2 - N
    // N*(N+1)/2 - 1 >= m >= N*(N-1)/2
    // (N+1)^2/2 >= N*(N+1)/2 - 1 >= m >= N*(N-1)/2 >= (N-1)^2/2
    // (N+1)^2/2 >= m >= (N-1)^2/2
    // N+1 >= sqrt(2m) >= N-1
    // sqrt(2m)-1 <= N <= sqrt(2m)+1

    assert(m >= 0);
    ll N_max = (long long) ceil(sqrt(2*m)) + 1;
    ll N_min = (long long) floor(sqrt(2*m)) - 1;
    // no need for binary search, since N_max - N_min <= 4
    for (ll N = N_min; N <= N_max; N++) {
        ll x = (N*(N+1))/2 - m;
        if (1 <= x && x <= N) {
            *x_pointer = x;
            *N_pointer = N;
            return true;
        }
    }

    return false;
}

char password_char_at(ll n) {
    assert(n >= 1);

    while (n > global_seed_len) {
        ll m = n - global_seed_len - 1;
        ll N = 0, x = 0;
        assert(decomp_N_x(m, &N, &x));
        n = x + N - 1;
    }

    assert(global_seed[n-1] != '\0');
    return global_seed[n-1];

    // unique decomposition
    // n = seed_len + N*(N+1)/2 + 1 - (N + 1 - k), 1 <= k <= N, also 1 <= x = N+1-k <= N
    // seed = "abcdeacbedccaedebcaecdebca"
    // seed_len = 5
    //  6 = 5 + 1*(1+1)/2 + 1 - (1) = a = 1 + 0
    //  7 = 5 + 2*(2+1)/2 + 1 - (2) = c = 2 + 1
    //  8 = 5 + 2*(2+1)/2 + 1 - (1) = b = 1 + 1
    //  9 = 5 + 3*(3+1)/2 + 1 - (3) = e = 3 + 2
    // 10 = 5 + 3*(3+1)/2 + 1 - (2) = d = 2 + 2
    // 11 = 5 + 3*(3+1)/2 + 1 - (1) = c = 1 + 2
    // 12 = 5 + 4*(4+1)/2 + 1 - (4) = c = 4 + 3 -> 7 -> 3
    // 13 = 5 + 4*(4+1)/2 + 1 - (3) = a = 3 + 3 -> 6 -> 1
    // 14 = 5 + 4*(4+1)/2 + 1 - (2) = e = 2 + 3 -> 5
    // 15 = 5 + 4*(4+1)/2 + 1 - (1) = d = 1 + 3 -> 4
    // 16 = 5 + 5*(5+1)/2 + 1 - (5) = e = 5 + 4 -> 9 -> 5
    // 17 = 5 + 5*(5+1)/2 + 1 - (4) = b = 4 + 4 -> 8 -> 2
    // 18 = 5 + 5*(5+1)/2 + 1 - (3) = c = 3 + 4 -> 7 -> 3
    // 19 = 5 + 5*(5+1)/2 + 1 - (2) = a = 2 + 4 -> 6 -> 1
    // 20 = 5 + 5*(5+1)/2 + 1 - (1) = e = 1 + 4 -> 5
    // em geral, temos a decomposição única:
    // n = seed_len + N*(N+1)/2 + 1 - x, 1 <= x <= N
    // novo_n = x + N-1.
    // 1 <= x = N*(N+1)/2 - (n - seed_len - 1) <= N
}

int main(int argc, char *argv[]) {
    FILE *fp = get_input_file(argc, argv);

    char *line = NULL;
    size_t size = 0;

    // get seed
    getline(&line, &size, fp);
    sscanf(line, "Seed: %s", global_seed);
    global_seed_len = strlen(global_seed);
    // get password start
    ll start;
    getline(&line, &size, fp);
    sscanf(line, "Password start: %lld", &start);
    // get password length
    int length;
    getline(&line, &size, fp);
    sscanf(line, "Password length: %d", &length);
    free(line);

    start += 100000000000000;

    char password[length + 1];
    for (int i = 0; i < length; i++) {
        password[i] = password_char_at(start + i);
    }
    password[length] = '\0';
    printf("%s\n", password);

    return 0;
}
