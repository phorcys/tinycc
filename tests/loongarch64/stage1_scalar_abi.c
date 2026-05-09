int puts(const char *);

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
    if (sum9i(1, 2, 3, 4, 5, 6, 7, 8, 9) != 18)
        return 1;
    if (sum10l(1, 2, 3, 4, 5, 6, 7, 8, 9, 10) != 20)
        return 2;
    if (sum9d(1, 2, 3, 4, 5, 6, 7, 8, 9) != 18.0)
        return 3;
    if (mix_args(1, 2.5, 3, 4.5, 5, 6.5f, 0, 7, 8.5) != 38.0)
        return 4;
    if (call_indirect(sum8i, 1, 2, 3, 4, 5, 6, 7, 8) != 9)
        return 5;
    if (dto_ul(42.0) != 42)
        return 6;
    if (fto_ui(17.0f) != 17)
        return 7;
    puts("stage1 ok");
    return 0;
}
