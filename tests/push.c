/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Arguments of calls that are pushed, with everything else that uses the stack at
   the same time: locals, spills, variable arrays, nested calls, large frames. */
#include <stdarg.h>
extern void abort(void);
#define NOINLINE __attribute__((noinline))
#define CHECK(x, value) do { if ((x) != (value)) abort(); } while (0)

typedef struct { int a, b; short c; } Small;
typedef struct { int v[40]; } Large;

int global = 1000;
static volatile int zero;
char text[8] = "abcdefg";

NOINLINE int f1(int a) { __asm__ volatile("" : : : "memory"); return a * 3 + 1; }
NOINLINE int f2(int a, int b) { __asm__ volatile("" : : : "memory"); return a * 7 - b; }
NOINLINE int f5(int a, int b, int c, int d, int e) {
  __asm__ volatile("" : : : "memory");
  return a + 2 * b + 3 * c + 5 * d + 7 * e;
}
NOINLINE long long wide(long long a, short b, signed char c, unsigned char d) {
  __asm__ volatile("" : : : "memory");
  return a * 2 + b + c + d;
}
NOINLINE double real(double a, float b) { return a * 2 + b; }
NOINLINE int small(Small s, int x) { return s.a + 2 * s.b + 3 * s.c + 4 * x; }
NOINLINE int large(int x, Large l) { return l.v[0] + l.v[39] * 2 + x; }
NOINLINE int none(void) { __asm__ volatile("" : : : "memory"); return global; }
NOINLINE void set(int *p, int x) { *p = x; }
NOINLINE void swap(int *p, int *q) { int t = *p; *p = *q; *q = t; }
NOINLINE int sum(int n, ...) {
  va_list ap;
  int s = 0;
  va_start(ap, n);
  while (n--)
    s = s * 3 + va_arg(ap, int);
  va_end(ap);
  return s;
}
NOINLINE void stop(int code) { if (code) abort(); }

/* The order of loads and pushes: every argument comes from the stack. */
NOINLINE int forward(int a, int b, int c, int d, int e) {
  return f5(e, d, c, b, a) + f5(a, a, b, b, c) * 2 + f2(e, a);
}
/* The release of one call is combined with the pushes of the next one. */
NOINLINE int sequence(int a, int b) {
  int r = f1(a);
  r += f1(b);
  r += f2(b, a);
  r += f2(a, b);
  none();
  r += f5(1, 200, 70000, a, b);
  r += f1(a);
  r += f2(0, -1);
  return r;
}
NOINLINE int nested(int a, int b) {
  return f2(f2(f1(a), f2(a, b)), f5(f1(b), a, f1(a), b, f2(b, f1(b))));
}
/* Addresses of locals while %sp moves */
NOINLINE int locals(int a, int b) {
  int x, y, z[4];
  set(&x, a);
  set(&y, b);
  swap(&x, &y);
  set(&z[3], x);
  set(z, y);
  swap(&z[0], &z[3]);
  return x * 1000 + y * 100 + z[0] * 10 + z[3] + f2(x, y) + sum(4, x, z[0], y, z[3]);
}
NOINLINE int indexed(int i) {
  char buf[16];
  for (int k = 0; k < 16; k++)
    buf[k] = k * i;
  __asm__ volatile("" : : "a"(buf) : "memory");
  return f5(buf[i], buf[i + 1], text[i], buf[i + 3], i) + sum(3, buf[i], text[i + 1], i);
}
NOINLINE int variable(int n, int a) {
  int v[n];
  for (int i = 0; i < n; i++)
    set(&v[i], f2(i, a));
  return f5(v[0], v[1], v[n - 1], n, a) + f2(v[2], v[3]);
}
NOINLINE int spill(int a, int b, int c, int d, int e) {
  int g = f1(a), h = f1(b), i = f1(c), j = f1(d), k = f1(e), l = f2(a, b),
      m = f2(b, c), n = f2(c, d), o = f2(d, e), p = f2(e, a), q = f2(a, c);
  int r = f5(g, h, i, j, k) + f5(l, m, n, o, p) + f5(q, p, g, o, h);
  return r + sum(11, g, h, i, j, k, l, m, n, o, p, q);
}
NOINLINE int bigframe(int a, int b) {
  int buf[10000];
  set(&buf[0], a);
  set(&buf[9999], b);
  return f5(buf[0], buf[9999], a, b, 3) + f2(buf[9999], buf[0]);
}
NOINLINE int paths(int a, int b) {
  if (a > 10)
    return f2(b, a);
  if (a == zero)
    return 77;
  if (b > 5) {
    f1(a);
    stop(zero);
    return f5(a, a, a, a, b);
  }
  return a - b;
}
NOINLINE int choose(int a, int b, int c) {
  return f5(a > b ? a : b, c ? a : 3, b < c, a == c ? b : c, a) + f2(c < 0 ? -c : c, a & b);
}
/* The value must be read before the stores that follow. */
NOINLINE int changes(int *p) {
  int old = *p, r;
  *p = 5;
  r = f2(old, *p);
  *p = 9;
  return r + f2(*p, old);
}
NOINLINE int loop(int n) {
  int s = 0;
  for (int i = 0; i < n; i++)
    s = f2(s, i) ^ f1(i);
  return s;
}
NOINLINE int call(int (*f)(int, int), int (**g)(int), int a) {
  return f(a, 6) + g[a](global) + (*g)(a);
}
NOINLINE int structs(int a) {
  Small s = {a, 2, 3};
  Large l;
  for (int i = 0; i < 40; i++)
    l.v[i] = i + a;
  return small(s, a) + large(a, l) + f2(s.a, l.v[7]) + small(s, 1);
}
NOINLINE long long mixed(int a, double x) {
  return wide(0x100000002LL + a, -3, -4, 250) + (long long)real(x, 1.5f) +
         wide(a, a, a, a);
}

int main(void) {
  int (*functions[4])(int) = {f1, f1, f1, f1};
  int x = 4;
  CHECK(forward(1, 2, 3, 4, 5), 153);
  CHECK(sequence(3, 4), 210520);
  CHECK(nested(2, 3), 139);
  CHECK(locals(3, 4), 4524);
  CHECK(indexed(2), 715);
  CHECK(variable(5, 2), 190);
  CHECK(spill(1, 2, 3, 4, 5), 483464);
  CHECK(bigframe(5, 6), 120);
  CHECK(paths(20, 1), -13);
  CHECK(paths(0, 1), 77);
  CHECK(paths(2, 6), 64);
  CHECK(paths(5, 2), 3);
  CHECK(choose(3, 2, 1), 40);
  CHECK(choose(1, 2, 0), 15);
  CHECK(changes(&x), 82);
  CHECK(x, 9);
  CHECK(loop(3), 11);
  CHECK(call(f2, functions, 3), 3026);
  CHECK(structs(5), 181);
  CHECK(mixed(1, 2.5), 8589934852LL);
  return 0;
}
