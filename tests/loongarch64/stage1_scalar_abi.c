#include <stdio.h>

static int sum9i(int a0, int a1, int a2, int a3, int a4,
                 int a5, int a6, int a7, int a8)
{
    return a0 + a7 + a8;
}

static long sum10l(long a0, long a1, long a2, long a3, long a4,
                   long a5, long a6, long a7, long a8, long a9)
{
    return a0 + a8 + a9;
}

static double sum9d(double a0, double a1, double a2, double a3, double a4,
                    double a5, double a6, double a7, double a8)
{
    return a0 + a7 + a8;
}

static double mix_args(int a0, double d0, int a1, double d1,
                       long a2, float f0, void *p, int a3, double d2)
{
    return a0 + a1 + a2 + a3 + d0 + d1 + f0 + d2 + (p != 0);
}

static int call_indirect(int (*fn)(int, int, int, int, int, int, int, int),
                         int a0, int a1, int a2, int a3,
                         int a4, int a5, int a6, int a7)
{
    return fn(a0, a1, a2, a3, a4, a5, a6, a7);
}

static int sum8i(int a0, int a1, int a2, int a3,
                 int a4, int a5, int a6, int a7)
{
    return a0 + a7;
}

static unsigned long dto_ul(double x)
{
    return (unsigned long)x;
}

static unsigned int fto_ui(float x)
{
    return (unsigned int)x;
}

int main(void)
{
    printf("sum9i=%d\n", sum9i(1, 2, 3, 4, 5, 6, 7, 8, 9));
    printf("sum10l=%ld\n", sum10l(1, 2, 3, 4, 5, 6, 7, 8, 9, 10));
    printf("sum9d=%.1f\n", sum9d(1, 2, 3, 4, 5, 6, 7, 8, 9));
    printf("mix=%.1f\n", mix_args(1, 2.5, 3, 4.5, 5, 6.5f,
                                  (void *)1, 7, 8.5));
    printf("indirect=%d\n", call_indirect(sum8i, 1, 2, 3, 4, 5, 6, 7, 8));
    printf("dto_ul=%lu\n", dto_ul(42.0));
    printf("fto_ui=%u\n", fto_ui(17.0f));
    return 0;
}

