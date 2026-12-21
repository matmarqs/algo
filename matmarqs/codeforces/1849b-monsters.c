#include <stdio.h>
#include <assert.h>

#include "../utils/heap/heap.h"

int a[300000] = { 0 };
int order[300000] = { 0 };
int N = 0;

int cmp_function(int x, int y) {
    assert(0 <= x && x < N);
    assert(0 <= y && y < N);
    if (a[x] == a[y]) {
        return y - x;  // smaller index has preference
    }
    return a[x] - a[y];  // highest health has preference
}

DEFINE_HEAP(heap_t, heap, int, cmp_function)

int main() {
    int t;
    scanf("%d", &t);

    for ( ; t > 0; t--) {
        int n, k;
        scanf("%d %d", &n, &k);

        /*
         * Monsters will only start being killed when all of them have
         * health <= k. While there are any of them with health > k, they
         * will be "tanking", protecting any monster from dying.
         * Therefore, we can substitute each initial monster health a[i] by
         * { a[i] % k, if a[i] is not divisible by k
         * { k, if a[i] is divisible by k
         */

        N = n;
        heap_t *h = heap_init(n);
        for (int i = 0; i < n; i++) {
            int a_i = 0;
            scanf("%d", &a_i);
            int r = a_i % k;
            a[i] = (r == 0) ? k : r;
            heap_insert(h, i);
        }

        int n_o = 0;
        while (!heap_is_empty(h)) {
            // extract the highest preference (highest health, smallest index)
            int j = heap_extract(h);
            if (a[j] > k) {
                // if damage is not enough, insert it again
                a[j] -= k;
                heap_insert(h, j);
            }
            else {
                // killed, extract it and put in 'order' array
                order[n_o++] = j;
            }
        }
        assert(n == n_o);

        for (int i = 0; i < n_o; i++) {
            printf("%d%c", order[i] + 1, (i == n_o - 1) ? '\n' : ' ');
        }

        heap_free(h);
    }
}
