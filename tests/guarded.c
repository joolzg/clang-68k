/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
// Arguments in registers when the stack is aligned, divisions behind a check,
// selects between vectors, products with negative constants.
#include <stdio.h>

static int bad;
static void check(const char *what, long got, long want) {
  if (got != want) {
    puts(what);
    bad = 1;
  }
}

__attribute__((noinline)) static void fill(char *p, int n) {
  if ((unsigned long)p & 15)
    bad = 1, puts("not aligned");
  while (n--)
    p[n] = n;
}
void (*volatile fillp)(char *, int) = fill;

__attribute__((noinline)) static int three(int *a, int *b, int c) {
  char t[32] __attribute__((aligned(16)));
  fillp(t, 32);
  return *a + *b + c + t[31];
}
__attribute__((noinline)) static int four(int *a, int *b, int c, int d) {
  char t[32] __attribute__((aligned(16)));
  fillp(t, 32);
  return *a + *b + c * 2 + d + t[31];
}
__attribute__((noinline)) static int vla(int *a, int *b, int c, int d) {
  char t[32] __attribute__((aligned(16)));
  char u[c];
  fillp(t, 32);
  u[c - 1] = d;
  __asm__ volatile("" : : "a"(u) : "memory");
  return *a + *b + c * 2 + u[c - 1] + t[31];
}

__attribute__((noinline)) int sdiv32(int *a, int n, int x, int d) {
  int s = 0;
  for (int i = 0; i < n; i++) {
    if (d != 0)
      s += x / d;
    s += a[i];
  }
  return s;
}
__attribute__((noinline)) unsigned urem32(unsigned *a, int n, unsigned x,
                                          unsigned d) {
  unsigned s = 0;
  for (int i = 0; i < n; i++) {
    if (a[i] > 100)
      s += x % d;
    s += a[i];
  }
  return s;
}
__attribute__((noinline)) int sdiv16(short *a, int n, short x, short d) {
  int s = 0;
  for (int i = 0; i < n; i++) {
    if (a[i] > 100)
      s += (short)(x / d);
    s += a[i];
  }
  return s;
}

typedef int v4 __attribute__((vector_size(16)));
__attribute__((noinline)) v4 mask(v4 a) { return a != 0; }
__attribute__((noinline)) void splat(int x, v4 *y) {
  *y = x ? (v4){-1, -1, -1, -1} : (v4){0, 0, 0, 0};
}
__attribute__((noinline)) int all(int x) { return x ? -1 : 0; }

__attribute__((noinline)) int mulneg(short x) { return x * -1234; }
__attribute__((noinline)) int mulmin(short x) { return x * -32768; }
__attribute__((noinline)) unsigned mulbig(unsigned short x) {
  return x * 51234u;
}

int main(void) {
  int a = 1, b = 2;
  volatile int x = 30, y = 40;
  check("three", three(&a, &b, x) + three(&b, &a, x + 1), 129);
  check("four", four(&a, &b, x, y) + four(&b, &a, x + 1, y), 270);
  check("vla", vla(&a, &b, x, y) + vla(&b, &a, x + 1, y), 270);

  int n[3] = {1, 2, 3};
  short h[3] = {1, 2, 3};
  check("sdiv32", sdiv32(n, 3, 100, 0), 6);
  check("sdiv32", sdiv32(n, 3, 100, -7), -36);
  check("urem32", urem32((unsigned *)n, 3, 100, 0), 6);
  n[1] = 200;
  check("urem32", urem32((unsigned *)n, 3, 100, 7), 206);
  check("sdiv16", sdiv16(h, 3, 100, 0), 6);

  v4 v = mask((v4){0, 5, -1, x - 30});
  check("mask", v[0] == 0 && v[1] == -1 && v[2] == -1 && v[3] == 0, 1);
  splat(x, &v);
  check("splat", v[0] + v[1] + v[2] + v[3], -4);
  splat(x - 30, &v);
  check("splat", v[0] | v[1] | v[2] | v[3], 0);
  check("all", all(x) * 2 + all(x - 30), -2);

  check("mulneg", mulneg(x), -37020);
  check("mulneg", mulneg(-x), 37020);
  check("mulmin", mulmin(-32768), 1073741824);
  check("mulbig", mulbig(65535) == 3357620190u, 1);
  puts(bad ? "bad" : "ok");
  return bad;
}
