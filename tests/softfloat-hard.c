/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
// Software floating point: the same operations on random and difficult numbers.
// softfloat.sh compares the output with the PC. Arguments: number of rounds,
// seed. Nearly equal numbers, numbers near powers of two, denormal and
// overflowing results, and factors and divisors with few bits.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long u64;
typedef unsigned u32;
static u64 st = 88172645463325252ULL;
static u64 rnd(void) {
  st ^= st << 13;
  st ^= st >> 7;
  st ^= st << 17;
  return st;
}
static double D(u64 u) {
  double d;
  memcpy(&d, &u, 8);
  return d;
}
static float S(u32 u) {
  float d;
  memcpy(&d, &u, 4);
  return d;
}
static u64 bd(double d) {
  u64 u;
  memcpy(&u, &d, 8);
  return d != d ? 0x7ff8000000000000ull : u;
}
static u32 bs(float f) {
  u32 u;
  memcpy(&u, &f, 4);
  return f != f ? 0x7fc00000 : u;
}
static u64 mant(void) {
  u64 r = rnd();
  int k = (r >> 4) & 63;
  switch (r & 7) {
  case 0:
    return 0;
  case 1:
    return ~0ull >> 12;
  case 2:
    return (1ull << (k % 52));
  case 3:
    return (~0ull >> 12) ^ (1ull << (k % 52));
  case 4:
    return (~0ull >> 12) >> (k % 52);
  case 5:
    return ((~0ull >> 12) << (k % 52)) & (~0ull >> 12);
  default:
    return rnd() >> 12;
  }
}
static u64 xd(int e) {
  return (rnd() & (1ull << 63)) |
         ((u64)(e < 0      ? 0
                : e > 2047 ? 2047
                           : e)
          << 52) |
         mant();
}
static u32 xs(int e) {
  return (rnd() & (1u << 31)) |
         ((u32)(e < 0     ? 0
                : e > 255 ? 255
                          : e)
          << 23) |
         (u32)(mant() >> 29);
}
static const char *const name[] = {"addd", "subd", "divd", "adds",
                                   "subs", "divs", "muld", "muls"};
static u64 h[8];
static void m(int k, u64 v) {
  h[k] = (h[k] ^ v) * 1099511628211ULL;
  h[k] ^= h[k] >> 29;
}
int main(int c, char **v) {
  int n = atoi(v[1]);
  for (int s = atoi(v[2]) * 7; s; s--)
    rnd();
  st ^= (u64)atoi(v[2]) << 40;
  static const int bd_[] = {-60, -54, -53, -52, -33, -32, -31, -17, -16,
                            -15, -2,  -1,  0,   0,   0,   1,   2,   15,
                            16,  17,  31,  32,  33,  52,  53,  54,  60};
  while (n--) {
    u64 r = rnd();
    int e = (r & 3)   ? (int)((r >> 8) & 2047)
            : (r & 4) ? (int)((r >> 8) & 63)
                      : 2047 - (int)((r >> 8) & 63),
        d = bd_[(r >> 32) % 27];
    volatile double a = D(xd(e)), b = D(xd(e + d)),
                    q = D(xd(e - 1023 + (int)((r >> 40) & 3) * 18 - 20)),
                    p = D(xd(1023 + d));
    if ((r >> 50 & 7) == 0)
      b = D(bd(a) ^ (rnd() & 1) << 63 ^ (rnd() & 3));
    int f = (r & 3)   ? (int)((r >> 8) & 255)
            : (r & 4) ? (int)((r >> 8) & 31)
                      : 255 - (int)((r >> 8) & 31),
        g = d / 2;
    volatile float x = S(xs(f)), y = S(xs(f + g)),
                   w = S(xs(f - 127 + (int)((r >> 40) & 3) * 10 - 12)),
                   z = S(xs(127 + g));
    if ((r >> 50 & 7) == 1)
      y = S(bs(x) ^ (u32)(rnd() & 1) << 31 ^ (u32)(rnd() & 3));
    m(0, bd(a + b));
    m(1, bd(a - b));
    m(2, bd(a / b));
    m(2, bd(a / q));
    m(2, bd(a / p));
    m(3, bs(x + y));
    m(4, bs(x - y));
    m(5, bs(x / y));
    m(5, bs(x / w));
    m(5, bs(x / z));
    volatile double i = D(xd(1023 - e + (int)((r >> 42) & 63) - 58)),
                    j = D(xd(2047 + 1023 - e - (int)((r >> 42) & 3)));
    volatile float k = S(xs(127 - f + (int)((r >> 42) & 31) - 27)),
                   l = S(xs(255 + 127 - f - (int)((r >> 42) & 3)));
    m(6, bd(a * b));
    m(6, bd(a * p));
    m(6, bd(a * i));
    m(6, bd(i * a));
    m(6, bd(a * j));
    m(7, bs(x * y));
    m(7, bs(x * z));
    m(7, bs(x * k));
    m(7, bs(k * x));
    m(7, bs(x * l));
  }
  for (int i = 0; i < 8; i++)
    printf("%s %08x%08x\n", name[i], (u32)(h[i] >> 32), (u32)h[i]);
}
