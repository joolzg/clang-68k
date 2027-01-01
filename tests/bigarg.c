/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* An argument of 128 KB on a realigned stack, while every register holds a value */
extern void abort(void);
struct big { char c[131072]; };
static struct big b;
__attribute__((noinline)) static int take(int a, struct big x) { return a + x.c[5] + x.c[131071]; }
__attribute__((noinline)) static int all(int *p) {
  __attribute__((aligned(16))) int v[4] = {1, 2, 3, 4};
  struct big l = b;
  int d0 = p[0], d1 = p[1], d2 = p[2], d3 = p[3], d4 = p[4], d5 = p[5], d6 = p[6], d7 = p[7];
  int *a0 = v, *a1 = p + 1, *a2 = p + 2, *a3 = p + 3;
  int i;
  __asm__("" : "+a"(a0));
  if ((unsigned long)a0 % 16) abort();
  for (i = 0; i < 3; i++) {
    l.c[5] += i;
    __asm__("add.l %1,%0\n\tadd.l %2,%0\n\tadd.l %3,%0\n\tadd.l %4,%0\n\tadd.l %5,%0\n\tadd.l %6,%0\n\tadd.l %7,%0\n\tadd.l (%8),%0\n\tadd.l (%9),%0\n\tadd.l (%10),%0\n\tadd.l (%11),%0"
            : "+d"(d0) : "d"(d1), "d"(d2), "d"(d3), "d"(d4), "d"(d5), "d"(d6), "d"(d7), "a"(a0), "a"(a1), "a"(a2), "a"(a3) : "cc", "memory");
    v[i] = d0 + l.c[131071];
    d0 += take(d0, l);
  }
  return d0 + v[0] + v[1] + v[2] + v[3];
}
int main(void) {
  static int p[8] = {3, 5, 7, 11, 13, 17, 19, 23};
  b.c[5] = 9; b.c[131071] = 4;
  if (all(p) != 4435) abort();
  return 0;
}
