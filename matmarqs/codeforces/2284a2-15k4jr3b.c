#include <stdio.h>

#define MAXN 100
int a[MAXN];
int tmp[MAXN];

/* Merge Sort em O(k log k) garantido no pior caso */
void merge_sort(int *arr, int l, int r) {
    if (l >= r) return;

    int mid = l + (r - l) / 2;
    merge_sort(arr, l, mid);
    merge_sort(arr, mid + 1, r);

    int i = l;       /* ponteiro da metade esquerda */
    int j = mid + 1; /* ponteiro da metade direita */
    int p = l;       /* ponteiro do array auxiliar */

    while (i <= mid && j <= r) {
        if (arr[i] <= arr[j]) {
            tmp[p++] = arr[i++];
        } else {
            tmp[p++] = arr[j++];
        }
    }
    while (i <= mid) tmp[p++] = arr[i++];
    while (j <= r)   tmp[p++] = arr[j++];

    for (int idx = l; idx <= r; idx++) {
        arr[idx] = tmp[idx];
    }
}

int main() {
    int t;
    scanf("%d", &t);

    for ( ; t > 0; t--) {
        int n;
        scanf("%d", &n);

        for (int i = 0; i < n; i++) {
            scanf("%d", &a[i]);
        }

        merge_sort(a, 0, n-1);

        long long c1 = 0, c2 = 0;
        for (int i = n-1; i >= 0; i--) {
            if (c1 <= c2) {
                c1 += (1 << a[i]);
            }
            else {
                c2 += (1 << a[i]);
            }
        }

        printf("%lld\n", c1*c2);
    }
    return 0;
}
