#include <stdarg.h>

int puts(const char *);

static long sum_ints(int n, ...)
{
    va_list ap;
    long s = 0;
    int i;
    va_start(ap, n);
    for (i = 0; i < n; ++i)
        s += va_arg(ap, int);
    va_end(ap);
    return s;
}

static double sum_doubles(int n, ...)
{
    va_list ap;
    double s = 0;
    int i;
    va_start(ap, n);
    for (i = 0; i < n; ++i)
        s += va_arg(ap, double);
    va_end(ap);
    return s;
}

static double mixed(int n, ...)
{
    va_list ap;
    int i;
    double d;
    va_start(ap, n);
    i = va_arg(ap, int);
    d = va_arg(ap, double);
    i += va_arg(ap, int);
    d += va_arg(ap, double);
    va_end(ap);
    return n + i + d;
}

int main(void)
{
    if (sum_ints(10, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10) != 55)
        return 1;
    if (sum_doubles(9, 1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0) != 45.0)
        return 2;
    if (mixed(5, 1, 2.5, 3, 4.5) != 16.0)
        return 3;
    puts("stage3 ok");
    return 0;
}
