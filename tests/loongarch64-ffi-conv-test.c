#include <stdint.h>
#include <stdio.h>

uint64_t d2u64(double x) { return (uint64_t)x; }
uint64_t f2u64(float x) { return (uint64_t)x; }
double u642d(uint64_t x) { return (double)x; }
float u642f(uint64_t x) { return (float)x; }
uintptr_t d2ptr(double x) { return (uintptr_t)(void *)(uintptr_t)x; }

int main(void)
{
    if (d2u64(4294967297.0) != 4294967297ULL) return 1;
    if (f2u64(65537.0f) != 65537ULL) return 2;
    if (u642d(4294967297ULL) != 4294967297.0) return 3;
    if (u642f(65537ULL) != 65537.0f) return 4;
    if (d2ptr(872981840.0) != 872981840ULL) return 5;
    puts("loongarch64 ffi conversion ok");
    return 0;
}
