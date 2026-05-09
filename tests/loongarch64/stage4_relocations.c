int printf(const char *, ...);

static long global_value = 123;
static long global_array[4] = { 1, 2, 3, 4 };

static long get_global(void)
{
    return global_value + global_array[2];
}

static long set_global(long x)
{
    global_value = x;
    global_array[1] = x + 1;
    return get_global() + global_array[1];
}

static int branch_loop(int n)
{
    int i, s = 0;
    for (i = 0; i < n; ++i) {
        if ((i & 1) == 0)
            s += i;
        else
            s -= i;
    }
    return s;
}

int main(void)
{
    printf("global=%ld\n", get_global());
    printf("set=%ld\n", set_global(50));
    printf("branch=%d\n", branch_loop(17));
    printf("addr=%d\n", &global_array[3] > &global_array[0]);
    return 0;
}
