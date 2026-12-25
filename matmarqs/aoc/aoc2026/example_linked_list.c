#include <stdio.h>

#define MAXN 100005

typedef struct {
    int val;
    int prev;
    int next;
} Node;

Node pool[MAXN];
int pool_ptr = 1;   // Next never-used index (0 is active list sentinel)
int free_head = 0;  // Head of the recycled free list (0 = empty)

void list_init(void) {
    pool_ptr = 1;
    free_head = 0;
    pool[0].prev = 0;
    pool[0].next = 0;
}

// O(1) allocation: reuses deleted slots first, falls back to bump pointer
int alloc_node(int val) {
    int idx;
    if (free_head != 0) {
        idx = free_head;
        free_head = pool[free_head].next; // Pop from free list
    } else {
        idx = pool_ptr++;                 // Grab fresh slot
    }
    pool[idx].val = val;
    return idx;
}

// Insert node 'idx' right after 'pos'
void list_insert_after(int pos, int idx) {
    int nxt = pool[pos].next;
    pool[idx].prev = pos;
    pool[idx].next = nxt;
    pool[pos].next = idx;
    pool[nxt].prev = idx;
}

// O(1) removal + push slot onto the free list for future reuse
void list_remove_and_free(int idx) {
    // 1. Unlink from active doubly linked list
    int prv = pool[idx].prev;
    int nxt = pool[idx].next;
    pool[prv].next = nxt;
    pool[nxt].prev = prv;

    // 2. Push onto intrusive free list using its now-unused 'next' field
    pool[idx].next = free_head;
    free_head = idx;
}

int main(void) {
    list_init();

    // Insert 3 nodes (uses indices 1, 2, 3)
    int a = alloc_node(10); list_insert_after(pool[0].prev, a);
    int b = alloc_node(20); list_insert_after(pool[0].prev, b);
    int c = alloc_node(30); list_insert_after(pool[0].prev, c);

    // Remove node 'b' (index 2 goes onto free_head)
    list_remove_and_free(b);

    // Insert a new node: immediately reuses index 2 instead of index 4!
    int d = alloc_node(99);
    list_insert_after(pool[0].prev, d);

    printf("Reused index: %d (pool_ptr stayed at %d)\n", d, pool_ptr);

    // Scan active list: 10 -> 30 -> 99
    for (int curr = pool[0].next; curr != 0; curr = pool[curr].next) {
        printf("%d ", pool[curr].val);
    }
    printf("\n");

    return 0;
}
