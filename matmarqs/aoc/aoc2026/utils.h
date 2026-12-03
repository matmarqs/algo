#define IMPLEMENT_UTILS() \
    int modulo(int a, int b) { \
        int result = a % b; \
        return result >= 0 ? result : result + b; \
    }
