/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
// Software floating point: the same operations on random and difficult numbers.
// softfloat.sh compares the output with the PC. Arguments: number of rounds,
// seed All operations and conversions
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
static const u64 sd[] = {0,
                         1ull << 63,
                         0x7ff0000000000000ull,
                         0xfff0000000000000ull,
                         0x7ff8000000000000ull,
                         1,
                         0x000fffffffffffffull,
                         0x0010000000000000ull,
                         0x7fefffffffffffffull,
                         0x3ff0000000000000ull,
                         0x3ff0000000000001ull,
                         0x3fefffffffffffffull,
                         0xbff0000000000000ull,
                         0x43e0000000000000ull,
                         0x41dfffffffc00000ull,
                         0x41e0000000000000ull,
                         0x36a0000000000000ull,
                         0x380fffffe0000000ull,
                         0x47efffffe0000000ull,
                         0x47effffff0000000ull,
                         0x3fe0000000000000ull,
                         0x3ff8000000000000ull};
static const u32 ss[] = {
    0,          1u << 31,   0x7f800000, 0xff800000, 0x7fc00000, 1,
    0x7fffff,   0x800000,   0x7f7fffff, 0x3f800000, 0x3f800001, 0x3f7fffff,
    0xbf800000, 0x5f000000, 0x4effffff, 0x4f000000, 0x3f000000, 0x3fc00000};
static u64 rd(void) {
  u64 r = rnd();
  switch (r & 7) {
  case 0:
    return sd[(r >> 8) % 22];
  case 1:
  case 2:
  case 3:
    return (r & 0x800fffffffffffffull) |
           ((u64)(1023 - 30 + ((r >> 52) & 63)) << 52);
  case 4:
    return (r & 0x800fffffffffffffull) | ((u64)((r >> 54) & 3) << 52);
  default:
    return rnd();
  }
}
static u32 rs(void) {
  u64 r = rnd();
  switch (r & 7) {
  case 0:
    return ss[(r >> 8) % 18];
  case 1:
  case 2:
  case 3:
    return (u32)(r >> 32 & 0x807fffff) |
           ((127 - 14 + (u32)((r >> 20) & 31)) << 23);
  case 4:
    return (u32)(r >> 32 & 0x807fffff) | (((r >> 20) & 3) << 23);
  default:
    return rnd() >> 32;
  }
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
enum { N = 26 };
static const char *nm[N] = {
    "addd", "subd", "muld", "divd", "adds", "subs", "muls", "divs", "d2s",
    "s2d",  "i2d",  "u2d",  "l2d",  "ul2d", "i2s",  "u2s",  "l2s",  "ul2s",
    "d2i",  "d2u",  "d2l",  "d2ul", "s2i",  "s2l",  "cmpd", "cmps"};
static u64 h[N];
static void m(int k, u64 v) {
  h[k] = (h[k] ^ v) * 1099511628211ULL;
  h[k] ^= h[k] >> 29;
}
int main(int c, char **v) {
  int n = atoi(v[1]);
  for (int s = atoi(v[2]); s; s--)
    rnd();
  st ^= (u64)atoi(v[2]) << 40;
  for (int i = 0; i < N; i++)
    h[i] = 14695981039346656037ULL;
  while (n--) {
    volatile double a = D(rd()), b = D(rd());
    volatile float x = S(rs()), y = S(rs());
    u64 r = rnd();
    if ((r & 3) == 1)
      b = a;
    if ((r & 3) == 2)
      y = x;
    int sh = (r >> 8) & 63;
    volatile u64 ul = rnd() >> sh;
    volatile long long l = (long long)rnd() >> sh;
    volatile int i = (int)l;
    volatile u32 u = (u32)ul;
    m(0, bd(a + b));
    m(1, bd(a - b));
    m(2, bd(a * b));
    m(3, bd(a / b));
    m(4, bs(x + y));
    m(5, bs(x - y));
    m(6, bs(x * y));
    m(7, bs(x / y));
    m(8, bs((float)a));
    m(9, bd((double)x));
    m(10, bd(i));
    m(11, bd(u));
    m(12, bd(l));
    m(13, bd(ul));
    m(14, bs(i));
    m(15, bs(u));
    m(16, bs(l));
    m(17, bs(ul));
    if (a > -2147483649.0 && a < 2147483648.0)
      m(18, (u32)(int)a);
    if (a > -1 && a < 4294967296.0)
      m(19, (u32)a);
    if (a >= -9223372036854775808.0 && a < 9223372036854775808.0)
      m(20, (long long)a);
    if (a > -1 && a < 18446744073709551616.0)
      m(21, (u64)a);
    if (x >= -2147483648.0f && x < 2147483648.0f)
      m(22, (u32)(int)x);
    if (x >= -9223372036854775808.0f && x < 9223372036854775808.0f)
      m(23, (long long)x);
    m(24, (a < b) | (a <= b) << 1 | (a > b) << 2 | (a >= b) << 3 |
              (a == b) << 4 | (a != b) << 5 | __builtin_isunordered(a, b) << 6 |
              (!(a < b)) << 7);
    m(25, (x < y) | (x <= y) << 1 | (x > y) << 2 | (x >= y) << 3 |
              (x == y) << 4 | (x != y) << 5 | __builtin_isunordered(x, y) << 6 |
              (!(x < y)) << 7);
  }
  for (int i = 0; i < N; i++)
    printf("%s %08x%08x\n", nm[i], (u32)(h[i] >> 32), (u32)h[i]);
}
