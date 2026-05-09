int printf(const char *, ...);

static int vla_sum(int n)
{
    int a[n];
    int i, s = 0;
    for (i = 0; i < n; ++i) {
        a[i] = i + 1;
        s += a[i];
    }
    return s;
}

static int computed_goto(int x)
{
    static void *labels[] = { &&zero, &&one, &&other };
    if (x < 0 || x > 1)
        goto *labels[2];
    goto *labels[x];
zero:
    return 10;
one:
    return 20;
other:
    return 30;
}

int main(void)
{
    printf("vla=%d\n", vla_sum(5));
    printf("goto=%d,%d,%d\n", computed_goto(0), computed_goto(1),
           computed_goto(7));
    return 0;
}
