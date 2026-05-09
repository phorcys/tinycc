int printf(const char *, ...);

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

    printf("i=%ld,%ld\n", i.a, i.b);
    printf("d=%.1f,%.1f\n", d.a, d.b);
    printf("m=%.1f,%ld\n", m.a, m.b);
    printf("b=%ld,%ld,%ld\n", b.a, b.b, b.c);
    return 0;
}
