/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* float/double return values across the clang/gcc ABI boundary, in both
   directions: libm calls, callbacks from libc, function pointers, builtins. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
static volatile double two = 2.0;
static volatile float fthree = 3.0f;
__attribute__((noinline)) static double half(double x) { return x / 2; }
__attribute__((noinline)) static float third(float x) { return x / 3; }
__attribute__((noinline)) double pick(int n, double a, double b) { return n ? a : b; }
static double (*volatile fp)(double) = sqrt;
int main(void) {
  printf("sqrt %.12f %.6f\n", sqrt(two), (double)sqrtf(fthree));
  printf("floor %.3f ceil %.3f fabs %.3f\n", floor(two + .7), ceil(two + .2), fabs(-two));
  printf("pow %.9f exp %.9f log %.9f\n", pow(two, 0.5), exp(two), log(two));
  printf("sin %.9f cos %.9f atan2 %.9f\n", sin(two), cos(two), atan2(two, -two));
  printf("hypot %.6f\n", hypot(two, 3 * two));
  printf("strtod %.6f atof %.6f\n", strtod("3.25", 0), atof("-1e3"));
  printf("own %.6f %.6f %.6f\n", half(two), (double)third(fthree), pick(0, 1, two));
  printf("ptr %.9f tail %.3f\n", fp(two), half(sqrt(two * 8)));
  int e; double m = frexp(two * 5, &e); printf("frexp %.4f %d lround %ld\n", m, e, lround(two * 1.3));
  printf("conv %d %u %.1f %lld\n", (int)(two * 1e6), (unsigned)(two * 1.6e9), (double)-7, (long long)(two * 1e12));
  printf("cmp %d %d %d\n", two < 3, two > 3, sqrt(-two) == sqrt(-two));
  return 0;
}
