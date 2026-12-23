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

typedef struct {
    int i;
    int j;
} Tuple_t;

#define MAX_N 140
int N = 0;  // the board is NxN
char board[MAX_N][MAX_N] = { 0 };
int global_num_wires = 0;

int priority(Tuple_t t) {
    char c = board[t.i][t.j];
    switch (c) {
    case '#':
        return 10;
    case 'F':
        return 9;
    case '7':
        return 8;
    case 'L':
        return 7;
    case 'J':
        return 6;
    case '-':
        return 5;
    case '|':
        return 4;
    default:
        abort();
        return 0;
    }
    abort();
    return 0;
}

int cmp_priority(Tuple_t a, Tuple_t b) {
    return priority(a) - priority(b);
}

#include "heap.h"
DEFINE_HEAP(Heap_t, heap, Tuple_t, cmp_priority)

int get_base_time(char c) {
    switch (c) {
    case '|':
        return 2;
        break;
    case '-':
        return 3;
        break;
    case 'F':
        return 5;
        break;
    case '7':
        return 7;
        break;
    case 'L':
        return 11;
        break;
    case 'J':
        return 13;
        break;
    default:
        return 0;
        break;
    }
    return 0;
}

long long calculate_microseconds(char map[][MAX_N], int n) {
    long long sum = 0;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            sum += get_base_time(map[i][j]) * (1 + i + 1000*j);
        }
    }
    return sum;
}

bool can_link_to_left(char c) { return (c == '7' || c == 'J' || c == '-' || c == '.'); }
bool can_link_to_right(char c) { return (c == 'F' || c == 'L' || c == '-' || c == '.'); }
bool can_link_to_top(char c) { return (c == 'L' || c == 'J' || c == '|' || c == '.'); }
bool can_link_to_bot(char c) { return (c == 'F' || c == '7' || c == '|' || c == '.'); }

bool necessarily_link_to_left(char c) { return (c == '7' || c == 'J' || c == '-'); }
bool necessarily_link_to_right(char c) { return (c == 'F' || c == 'L' || c == '-'); }
bool necessarily_link_to_top(char c) { return (c == 'L' || c == 'J' || c == '|'); }
bool necessarily_link_to_bot(char c) { return (c == 'F' || c == '7' || c == '|'); }

unsigned int convert_to_flag(bool can_F, bool can_7, bool can_L, bool can_J,
                             bool can_horiz, bool can_vert) {
    unsigned int sum = 0;

    /*
     * F7LJ-| - character flag
     * 111111 - bit
     * 543210 - exponent
     */

    if (can_F) {
        sum += 1;
    }
    sum <<= 1;

    if (can_7) {
        sum += 1;
    }
    sum <<= 1;

    if (can_L) {
        sum += 1;
    }
    sum <<= 1;

    if (can_J) {
        sum += 1;
    }
    sum <<= 1;

    if (can_horiz) {
        sum += 1;
    }
    sum <<= 1;

    if (can_vert) {
        sum += 1;
    }

    return sum;
}

bool flag_can_vert(unsigned int flag) { return (flag & 1) == 1; }
bool flag_can_horiz(unsigned int flag) { return ((flag & 2) >> 1) == 1; }
bool flag_can_J(unsigned int flag) { return ((flag & 4) >> 2) == 1; }
bool flag_can_L(unsigned int flag) { return ((flag & 8) >> 3) == 1; }
bool flag_can_7(unsigned int flag) { return ((flag & 16) >> 4) == 1; }
bool flag_can_F(unsigned int flag) { return ((flag & 32) >> 5) == 1; }

int flag_sum(unsigned int flag) {
    int sum = 0;
    while (flag != 0) {
        sum += (int) (flag & 1);
        flag >>= 1;
    }
    return sum;
}

bool configure_flag(int i, int j) {
    if (!(0 <= i && i <= N-1)) {
        return false;
    }
    if (!(0 <= j && j <= N-1)) {
        return false;
    }
    if (board[i][j] != '.') {
        return false;
    }

    bool can_F = false;
    if (j < N-1 && can_link_to_left(board[i][j+1]) && i < N-1 && can_link_to_top(board[i+1][j])) {
        can_F = true;
    }

    bool can_7 = false;
    if (j > 0 && can_link_to_right(board[i][j-1]) && i < N-1 && can_link_to_top(board[i+1][j])) {
        can_7 = true;
    }

    bool can_L = false;
    if (j < N-1 && can_link_to_left(board[i][j+1]) && i > 0 && can_link_to_bot(board[i-1][j])) {
        can_L = true;
    }

    bool can_J = false;
    if (j > 0 && can_link_to_right(board[i][j-1]) && i > 0 && can_link_to_bot(board[i-1][j])) {
        can_J = true;
    }

    bool can_horiz = false;
    if (j > 0 && can_link_to_right(board[i][j-1]) && j < N-1 && can_link_to_left(board[i][j+1])) {
        can_horiz = true;
    }

    bool can_vert = false;
    if (i > 0 && can_link_to_bot(board[i-1][j]) && i < N-1 && can_link_to_top(board[i+1][j])) {
        can_vert = true;
    }

    unsigned int flag = convert_to_flag(can_F, can_7, can_L, can_J, can_horiz, can_vert);
    //printf("i = %d, j = %d, flag = %b\n", i, j, flag);
    //abort();

    int bit_sum = flag_sum(flag);
    if (bit_sum == 1) {
        if (can_F) {
            board[i][j] = 'F';
        }
        if (can_7) {
            board[i][j] = '7';
        }
        if (can_L) {
            board[i][j] = 'L';
        }
        if (can_J) {
            board[i][j] = 'J';
        }
        if (can_horiz) {
            board[i][j] = '-';
        }
        if (can_vert) {
            board[i][j] = '|';
        }
        return true;
    }
    else {
        if (j < N-1 && necessarily_link_to_left(board[i][j+1]) && i < N-1 && necessarily_link_to_top(board[i+1][j])) {
            board[i][j] = 'F';
            return true;
        }

        if (j > 0 && necessarily_link_to_right(board[i][j-1]) && i < N-1 && necessarily_link_to_top(board[i+1][j])) {
            board[i][j] = '7';
            return true;
        }

        if (j < N-1 && necessarily_link_to_left(board[i][j+1]) && i > 0 && necessarily_link_to_bot(board[i-1][j])) {
            board[i][j] = 'L';
            return true;
        }

        if (j > 0 && necessarily_link_to_right(board[i][j-1]) && i > 0 && necessarily_link_to_bot(board[i-1][j])) {
            board[i][j] = 'J';
            return true;
        }

        if (j > 0 && necessarily_link_to_right(board[i][j-1]) && j < N-1 && necessarily_link_to_left(board[i][j+1])) {
            board[i][j] = '-';
            return true;
        }

        if (i > 0 && necessarily_link_to_bot(board[i-1][j]) && i < N-1 && necessarily_link_to_top(board[i+1][j])) {
            board[i][j] = '|';
            return true;
        }
    }
    return false;
}

void if_config_flag_insert(Heap_t *pq, int i, int j) {
    if (configure_flag(i, j)) {
        heap_insert(pq, (Tuple_t) { .i = i, .j = j });
    };
}

bool visited[MAX_N][MAX_N] = { 0 };
Tuple_t backtrack[MAX_N][MAX_N] = { 0 };
static int global_visited = 0;

bool dfs_step(int i_src, int j_src, int i_dst, int j_dst);

bool dfs_if_backtrack(int i_next, int j_next, int i_src, int j_src, int i_dst, int j_dst) {
    if (!(0 <= i_next && i_next <= N-1) || !(0 <= j_next && j_next <= N-1)) {
        return false;
    }
    if (dfs_step(i_next, j_next, i_dst, j_dst)) {
        backtrack[i_next][j_next] = (Tuple_t) { .i = i_src, .j = j_src };
        return true;
    }
    return false;
}

bool dfs_step(int i_src, int j_src, int i_dst, int j_dst) {
    if (!(0 <= i_src && i_src <= N-1) || !(0 <= j_src && j_src <= N-1)) {
        return false;
    }
    /* if found the destination, return directly */
    if (i_src == i_dst && j_src == j_dst) {
        if (global_visited == global_num_wires) {
            return true;
        }
        return false;
    }
    if (visited[i_src][j_src]) {
        return false;
    }
    visited[i_src][j_src] = true;
    global_visited++;
    char c = board[i_src][j_src];
    if (c == 'F') {
        if (dfs_if_backtrack(i_src, j_src + 1, i_src, j_src, i_dst, j_dst)) return true;
        if (dfs_if_backtrack(i_src + 1, j_src, i_src, j_src, i_dst, j_dst)) return true;
    }
    else if (c == '7') {
        if (dfs_if_backtrack(i_src + 1, j_src, i_src, j_src, i_dst, j_dst)) return true;
        if (dfs_if_backtrack(i_src, j_src - 1, i_src, j_src, i_dst, j_dst)) return true;
    }
    else if (c == 'L') {
        if (dfs_if_backtrack(i_src - 1, j_src, i_src, j_src, i_dst, j_dst)) return true;
        if (dfs_if_backtrack(i_src, j_src + 1, i_src, j_src, i_dst, j_dst)) return true;
    }
    else if (c == 'J') {
        if (dfs_if_backtrack(i_src, j_src - 1, i_src, j_src, i_dst, j_dst)) return true;
        if (dfs_if_backtrack(i_src - 1, j_src, i_src, j_src, i_dst, j_dst)) return true;
    }
    else if (c == '-') {
        if (dfs_if_backtrack(i_src, j_src + 1, i_src, j_src, i_dst, j_dst)) return true;
        if (dfs_if_backtrack(i_src, j_src - 1, i_src, j_src, i_dst, j_dst)) return true;
    }
    else if (c == '|') {
        if (dfs_if_backtrack(i_src + 1, j_src, i_src, j_src, i_dst, j_dst)) return true;
        if (dfs_if_backtrack(i_src - 1, j_src, i_src, j_src, i_dst, j_dst)) return true;
    }
    else if (c == '.') {
        if (dfs_if_backtrack(i_src, j_src + 1, i_src, j_src, i_dst, j_dst)) return true;
        if (dfs_if_backtrack(i_src + 1, j_src, i_src, j_src, i_dst, j_dst)) return true;
        if (dfs_if_backtrack(i_src, j_src - 1, i_src, j_src, i_dst, j_dst)) return true;
        if (dfs_if_backtrack(i_src - 1, j_src, i_src, j_src, i_dst, j_dst)) return true;
    }
    visited[i_src][j_src] = false;
    global_visited--;
    return false;
}

bool dfs_init(int i_src, int j_src, int i_dst, int j_dst) {
    global_visited = 0;
    memset(visited, 0, sizeof(visited));
    memset(backtrack, -1, sizeof(backtrack));
    visited[i_src][j_src] = true;
    global_visited++;
    if (i_src == 0 && j_src == 0) { /* 'F' top left */
        if (dfs_if_backtrack(i_src, j_src + 1, i_src, j_src, i_dst, j_dst)) return true;
    }
    fprintf(stderr, "dfs_init: Not found!\n");
    return false;
}

Tuple_t path_cycle[MAX_N*MAX_N + 1];

int main(int argc, char *argv[]) {
    FILE *fp = get_input_file(argc, argv);

    int i = 0;
    Heap_t *pq = heap_init(MAX_N); // has automatic resizing

    char *line = NULL;
    size_t size = 0;
    int nread = -1;
    while ((nread = getline(&line, &size, fp)) != -1) {
        N = nread - 1; // getline reads the '\n' too
        for (int j = 0; j < N; j++) {
            board[i][j] = line[j];
            if (board[i][j] != '.') {
                heap_insert(pq, (Tuple_t) { .i = i, .j = j });
            }
            if (board[i][j] != '#') {
                global_num_wires++;
            }
        }
        i++;
    }
    free(line);

    if (board[0][0] == '.') {
        board[0][0] = 'F';
        heap_insert(pq, (Tuple_t) { .i = 0, .j = 0 });
    }
    if (board[0][N-1] == '.') {
        board[0][N-1] = '7';
        heap_insert(pq, (Tuple_t) { .i = 0, .j = N-1 });
    }
    if (board[N-1][0] == '.') {
        board[N-1][0] = 'L';
        heap_insert(pq, (Tuple_t) { .i = N-1, .j = 0 });
    }
    if (board[N-1][N-1] == '.') {
        board[N-1][N-1] = 'J';
        heap_insert(pq, (Tuple_t) { .i = N-1, .j = N-1 });
    }

    while (!heap_is_empty(pq)) {
        Tuple_t t = heap_extract(pq);
        int i = t.i;
        int j = t.j;
        if_config_flag_insert(pq, i+1, j);
        if_config_flag_insert(pq, i-1, j);
        if_config_flag_insert(pq, i, j+1);
        if_config_flag_insert(pq, i, j-1);
    }
    heap_free(pq);

    path_cycle[0] = (Tuple_t) { .i = 0, .j = 0 }; /* starts at top-left 'F' */

    if (dfs_init(0, 0, 0, 0)) {
        Tuple_t tail = (Tuple_t) { .i = 0, .j = 0 };
        for (int i = global_visited - 1; i >= 0; i--) {
            path_cycle[i + 1] = tail;
            tail = backtrack[tail.i][tail.j];
        }

        for (int i = 0; i < global_visited + 1; i++) {
            Tuple_t t = path_cycle[i];
            printf("i = %d, j = %d\n", t.i, t.j);
        }
    }

    //dump_matrix_flat(board, N, N, "%c");
    printf("%lld\n", calculate_microseconds(board, N));

    return 0;
}
