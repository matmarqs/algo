#ifndef _MY_DOUBLE_H
#define _MY_DOUBLE_H

double double_abs(double x) {
    return (x >= 0) ? x : -x;
}

bool double_is_zero(double x) {
    return (double_abs(x) <= 1e-7) ? true : false;
}

#endif /* _DOUBLE_H */
