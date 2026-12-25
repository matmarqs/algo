#include <stdio.h>

#define debug(variable) \
    printf("DEBUG: "#variable" = %d\n", variable);

int main() {
    int x = 3;
    debug(x);
    return 0;
}
