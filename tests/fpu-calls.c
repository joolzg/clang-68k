/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Calls with floating point between two compilers. fpu.sh builds the parts with
   clang and gcc in all combinations. */
#include <stdarg.h>
typedef struct { double d; } D1;
typedef struct { float f; } F1;
typedef struct { float a, b; } F2;
typedef struct { double a, b; } D2;
typedef _Complex float CF;
typedef _Complex double CD;
extern int log_[];
double add(double a, float b, int c, double d);
float half(float a);
D1 d1(D1 a); F1 f1(F1 a); F2 f2(F2 a); D2 d2(D2 a);
CF cf(CF a); CD cd(CD a);
double sum(int n, ...);
double through(double (*f)(double), double a);
void clobber(double *p);
double deep(int n, double a, double b, double c, double d, double e, double f, double g);
int below(double a, double b);
long long wide(double a); double narrow(long long a);
void overlap(char *p, int from, int to);

#ifdef CALLEE
double add(double a, float b, int c, double d) { return a + 2 * b + 3 * c + 4 * d; }
float half(float a) { return a / 2; }
D1 d1(D1 a) { a.d += 1; return a; }
F1 f1(F1 a) { a.f += 1; return a; }
F2 f2(F2 a) { F2 r = {a.b, a.a}; return r; }
D2 d2(D2 a) { D2 r = {a.b, a.a}; return r; }
CF cf(CF a) { return a * 2.0f; }
CD cd(CD a) { return a * 2.0; }
double sum(int n, ...) {
  va_list l;
  double r = 0;
  va_start(l, n);
  while (n--) { r += va_arg(l, double); r += va_arg(l, int); }
  va_end(l);
  return r;
}
double through(double (*f)(double), double a) { double k = a * 3; return f(a) + k; }
/* Uses all registers, and must restore %fp2 to %fp7. */
void clobber(double *p) {
  double a = p[0], b = p[1], c = p[2], d = p[3], e = p[4], f = p[5], g = p[6], h = p[7], i = p[8];
  for (int n = 0; n < 3; ++n) {
    double t = a * b + c; a = b - d; b = c + e * f; c = d - g; d = e + h; e = f * i; f = g - a; g = h + b; h = i; i = t;
  }
  p[0] = a; p[1] = b; p[2] = c; p[3] = d; p[4] = e; p[5] = f; p[6] = g; p[7] = h; p[8] = i;
}
double deep(int n, double a, double b, double c, double d, double e, double f, double g) {
  return n ? deep(n - 1, b, c, d, e, f, g, a + n) + a * g : a - b;
}
int below(double a, double b) { return a < b; }
long long wide(double a) { return a; }
double narrow(long long a) { return a; }
/* The copy is two integers, and the second one must be read before the first one is written. */
void overlap(char *p, int from, int to) { double d; __builtin_memcpy(&d, p + from, 8); __builtin_memcpy(p + to, &d, 8); }
#else
#include <stdio.h>
#include <stdlib.h>
static double twice(double a) { return a * 2; }
static __attribute__((noinline)) void copy(double *p, double *q) { *q = *p; }
#define CHECK(x) do { if (!(x)) { printf("FAIL %s\n", #x); bad = 1; } } while (0)
int main(void) {
  int bad = 0;
  volatile double one = 1;
  CHECK(add(1.5, 2.25f, -3, 1e10) == 1.5 + 4.5 - 9 + 4e10);
  CHECK(half(3) == 1.5f);
  CHECK(d1((D1){4.5}).d == 5.5);
  CHECK(f1((F1){4.5f}).f == 5.5f);
  F2 a = f2((F2){1, 2}); CHECK(a.a == 2 && a.b == 1);
  D2 b = d2((D2){1, 2}); CHECK(b.a == 2 && b.b == 1);
  CF c = cf(1.5f + 2.0fi); CHECK(__real__ c == 3 && __imag__ c == 4);
  CD d = cd(1.5 + 2.0i); CHECK(__real__ d == 3 && __imag__ d == 4);
  CHECK(sum(3, 1.5, 2, 2.5, 3, (double)1.25f, 4) == 14.25);
  CHECK(through(twice, 5) == 25);
  /* These live in %fp2 to %fp7 during the calls. */
  double k1 = one + 1, k2 = one + 2, k3 = one + 3, k4 = one + 4, k5 = one + 5, k6 = one + 6, k7 = one / 3;
  double p[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
  for (int i = 0; i < 2; ++i) { clobber(p); k1 += k2; k7 += one / 3; }
  CHECK(k1 == 8 && k2 == 3 && k3 == 4 && k4 == 5 && k5 == 6 && k6 == 7);
  CHECK((float)k7 == 1.0f);
  double q = 0;
  for (int i = 0; i < 9; ++i) q = q / 2 + p[i];
  printf("%.10g\n", q);
  printf("%.10g\n", deep(12, 1, 2, 3, 4, 5, 6, 7));
  CHECK(below(1, 2) == 1 && below(2, 1) == 0 && below(one / 0, one / 0) == 0);
  CHECK(wide(-1e15) == -1000000000000000ll && narrow(1ll << 52) == 4503599627370496.0);
  char t[17] = "0123456789abcdef";
  overlap(t, 0, 4); CHECK(!__builtin_memcmp(t, "0123" "01234567" "cdef", 16));
  overlap(t, 4, 0); CHECK(!__builtin_memcmp(t, "01234567" "4567" "cdef", 16));
#ifdef __clang__ /* gcc -O0 uses the FPU, which changes a signaling NaN. */
  union { int i[2]; double d; } nan = {{0x7ff00000, 1}}, nan2;
  copy(&nan.d, &nan2.d);
  CHECK(nan2.i[0] == 0x7ff00000 && nan2.i[1] == 1);
#endif
  puts(bad ? "bad" : "good");
  return bad;
}
#endif
