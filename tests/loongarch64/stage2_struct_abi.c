int puts(const char *);

struct two_i64 { long a, b; };
struct two_d { double a, b; };
struct mixed { double a; long b; };
struct big { long a, b, c; };

static struct two_i64 add_i64(struct two_i64 x)
{
    x.a += 10;
    x.b += 20;
    return x;
}

static struct two_d add_d(struct two_d x)
{
    x.a += 1.5;
    x.b += 2.5;
    return x;
}

static struct mixed add_mixed(struct mixed x)
{
    x.a += 3.5;
    x.b += 4;
    return x;
}

static struct big add_big(struct big x)
{
    x.a += 1;
    x.b += 2;
    x.c += 3;
    return x;
}

int main(void)
{
    struct two_i64 i = add_i64((struct two_i64){1, 2});
    struct two_d d = add_d((struct two_d){1, 2});
    struct mixed m = add_mixed((struct mixed){1, 2});
    struct big b = add_big((struct big){1, 2, 3});

    if (i.a != 11 || i.b != 22)
        return 1;
    if (d.a != 2.5 || d.b != 4.5)
        return 2;
    if (m.a != 4.5 || m.b != 6)
        return 3;
    if (b.a != 2 || b.b != 4 || b.c != 6)
        return 4;
    puts("stage2 ok");
    return 0;
}
