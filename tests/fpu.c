/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Prints the result of every kind of operation of the FPU for random operands.
   fpu.sh compares it with the same program on the PC. usage: fpu rounds seed */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned long long u64;
typedef unsigned u32;
#define NI __attribute__((noinline))

static u64 state;
static u64 rnd(void) {
  state ^= state << 13; state ^= state >> 7; state ^= state << 17;
  return state;
}
static double D(u64 u) { double d; memcpy(&d, &u, 8); return d; }
static float S(u32 u) { float d; memcpy(&d, &u, 4); return d; }
/* Every NaN prints as the same one. */
static u64 bitsD(double d) { u64 u; memcpy(&u, &d, 8); return d != d ? 0x7ff8000000000000ull : u; }
static u32 bitsS(float d) { u32 u; memcpy(&u, &d, 4); return d != d ? 0x7fc00000 : u; }
/* Zeros, denormals, infinities, NaNs, numbers near 1, and all others */
static u64 randomD(void) {
  u64 r = rnd(), m = rnd() >> 12;
  int k = r & 7, e = k == 0 ? 0 : k == 1 ? 2047 : k < 5 ? 1023 - 40 + (r >> 8 & 63) : r >> 8 & 2047;
  if ((r >> 20 & 3) == 0) m &= ~0ull << 30;
  if ((r >> 22 & 15) == 0) m = 0;
  return (r & 1ull << 63) | (u64)e << 52 | m;
}
static u32 randomS(void) {
  u64 r = rnd();
  u32 m = rnd() >> 41;
  int k = r & 7, e = k == 0 ? 0 : k == 1 ? 255 : k < 5 ? 127 - 20 + (r >> 8 & 31) : r >> 8 & 255;
  if ((r >> 22 & 15) == 0) m = 0;
  return (u32)(r >> 32 & 0x80000000u) | (u32)e << 23 | m;
}

#define PD(name, x) printf(#name " %016llx\n", bitsD(x))
#define PS(name, x) printf(#name " s%08x\n", bitsS(x))
#define PI(name, x) printf(#name " i%d\n", (int)(x))

/* As values and as branches */
NI static int cmpd(double a, double b) {
  return (a < b) | (a <= b) << 1 | (a > b) << 2 | (a >= b) << 3 | (a == b) << 4 | (a != b) << 5 |
         !(a < b) << 6 | !(a >= b) << 7 | __builtin_isunordered(a, b) << 8 |
         __builtin_islessgreater(a, b) << 9 | !__builtin_islessgreater(a, b) << 10 |
         !(a > b) << 11 | !(a <= b) << 12;
}
NI static int cmps(float a, float b) {
  int r = 0;
  if (a < b) r |= 1;
  if (a <= b) r |= 2;
  if (a > b) r |= 4;
  if (a >= b) r |= 8;
  if (a == b) r |= 16;
  if (a != b) r |= 32;
  if (__builtin_isunordered(a, b)) r |= 64;
  if (!(a < b)) r |= 128;
  if (!(a >= b)) r |= 256;
  return r;
}
NI static double selectD(double a, double b, double x, double y) { return a < b ? x : y; }
NI static int selectI(float a, float b, int x, int y) { return a >= b ? x : y; }
NI static double selectByInt(int a, int b, double x, double y) { return a < b ? x : y; }

int main(int argc, char **argv) {
  int n = argc > 1 ? atoi(argv[1]) : 1000;
  state = 88172645463325252ull * (argc > 2 ? atoi(argv[2]) : 1);
  while (n--) {
    volatile double a = D(randomD()), b = D(randomD());
    volatile float x = S(randomS()), y = S(randomS());
    volatile int i = rnd();
    volatile short h = rnd();
    volatile unsigned u = rnd();
    volatile signed char k = rnd();
    volatile long long l = (long long)rnd() >> (rnd() & 63);
    volatile u64 ul = rnd() >> (rnd() & 63);
    PD(addd, a + b); PD(subd, a - b); PD(muld, a * b); PD(divd, a / b);
    PS(adds, x + y); PS(subs, x - y); PS(muls, x * y); PS(divs, x / y);
    PD(sqrtd, __builtin_sqrt(a)); PS(sqrts, __builtin_sqrtf(x));
    PD(negd, -a); PS(negs, -x); PD(absd, __builtin_fabs(a)); PS(abss, __builtin_fabsf(x));
    PS(d2s, a); PD(s2d, x); PD(copysign, __builtin_copysign(a, b));
    PD(i2d, i); PS(i2s, i); PD(h2d, h); PS(h2s, h); PD(k2d, k); PD(u2d, u); PS(u2s, u);
    PD(l2d, l); PS(l2s, l); PD(ul2d, ul); PS(ul2s, ul);
    PI(l2dcmp, (double)l == l); PI(ul2dcmp, (double)ul == ul); PI(i2scmp, (float)i == i);
    PD(memi, a + i); PD(memh, a * h); PD(mems, a - x); PS(memsh, x + h); PS(memsi, x * i);
    PD(const1, a * 0.1); PD(const2, a + 1.0); PS(const3, x - 0.1f); PS(const4, 2.5f * x);
    if (a < 2147483647.0 && a > -2147483648.0) {
      PI(d2i, a); PI(d2h, (short)(int)a); PD(trunc, __builtin_trunc(a));
    }
    if (a >= 0 && a < 4294967295.0) PI(d2u, (unsigned)a);
    if (x < 2147483000.f && x > -2147483000.f) PI(s2i, x);
    if (x >= 0 && x < 4294960000.f) PI(s2u, (unsigned)x);
    PI(cmpd, cmpd(a, b)); PI(cmpd_equal, cmpd(a, a)); PI(cmpd_zero, cmpd(a, 0));
    PI(cmps, cmps(x, y)); PI(cmps_equal, cmps(x, x));
    PD(selectD, selectD(a, b, b, a)); PI(selectI, selectI(x, y, i, u)); PD(selectByInt, selectByInt(i, h, a, b));
  }
  return 0;
}
