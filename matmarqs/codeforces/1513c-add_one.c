#include <stdio.h>

// +10 because it surpass 0..9 digits, +1 because starts at zero
#define MAX_M 200011    /* m <= 2 * 10^5 */
#define MOD 1000000007  /* MOD = 10^9 + 7 */

/* an estimative of the length of the string of the number 'n' is len_n * 2^(m / 10), that is:
 * on every 10 operations, the length of the string is doubled.
 * To be safe, we set the superior estimative as sup = len * 2^(m/10 + 1) + 1
 * The maximum value of is m <= 2 * 10^5 and the maximum of n is n <= 10^9.
 * So len_n = floor(log_10(n)) + 1 <= 9 + 1 = 10, and:
 * max_len <= 10 * 2^((2*10^5)/10 + 1) + 1 = 10 * 2^(20000 + 1) + 1
 * max_len = 10 * 2^20001 + 1
 * IMPOSSIBLE TO STORAGE THE WHOLE STRING.
 */

/* 99 : m=0  => { 9: 2 }
 * 1010 : m=1 => { 0: 2, 1: 2 }
 * 1919 : m=10 => { 1: 2, 9: 2 }
 * 11191119 : m=20 => { 1: 6, 9: 2 }
 * 1111111911111119 : m=30 => { 1: 14, 9: 2 }
 *
 * 3875 : m=0 => { 3: 1, 5: 1, 7: 1, 8: 1 }
 * 13181715 : m=0 => { 3: 1, 5: 1, 7: 1, 8: 1 }
 *
 * len ~= len_0 * 2^(m/10)
 *
 * sum_{n=0,...,9} count(num_digits(n)) = len
*/

int a[MAX_M] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 2, 0 };

#define SWAP(type, a, b) do { type t_ = (a); (a) = (b); (b) = t_; } while (0)

void precompute() {
    for (int m = 11; m <= MAX_M; m++) {
        a[m] = (a[m-9] + a[m-10]) % MOD;
    }
}

void solve(int n, int m) {
    int sum = 0;
    do {
        int d = n % 10;
        sum = (sum + a[m + d]) % MOD;
        n /= 10;
    } while (n > 0);
    printf("%d\n", sum);
}

int main() {
    precompute();

    int t;

    scanf("%d", &t);
    for ( ; t > 0; t--) {
        int n, m;
        scanf("%d %d", &n, &m);
        solve(n, m);
    }
    return 0;
}
