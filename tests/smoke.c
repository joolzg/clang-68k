/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Exercises integer, 64-bit, struct, recursion, varargs and libc calls.
   Prints one line per check so the output can be diffed against gcc's. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdint.h>

struct point { int x; short y; char tag; };

__attribute__((noinline)) static unsigned fib(unsigned n) {
  return n < 2 ? n : fib(n - 1) + fib(n - 2);
}
__attribute__((noinline)) static uint64_t mix(uint64_t a, uint64_t b) {
  return (a * b) ^ (a >> 7) ^ (b << 13);
}
__attribute__((noinline)) static int64_t divmod(int64_t a, int64_t b) {
  return a / b + a % b;
}
__attribute__((noinline)) static int sum(int n, ...) {
  va_list ap; int s = 0;
  va_start(ap, n);
  while (n--) s += va_arg(ap, int);
  va_end(ap);
  return s;
}
__attribute__((noinline)) static int classify(int c) {
  switch (c) {
  case 0: return 11; case 1: return 7; case 2: return 5; case 3: return 23;
  case 4: return 42; case 5: return 3; case 6: return 99; default: return -1;
  }
}
static int cmp(const void *a, const void *b) {
  int x = *(const int *)a, y = *(const int *)b;
  return (x > y) - (x < y);
}

int main(void) {
  volatile uint32_t one = 1;
  printf("big-endian %d\n", *(volatile unsigned char *)&one == 0);
  printf("fib %u\n", fib(20));
  printf("mix %llx\n", (unsigned long long)mix(0x123456789abcdefULL, 0xfedcba987ULL));
  printf("divmod %lld\n", (long long)divmod(-1234567890123LL, 98765));
  printf("sum %d\n", sum(5, 1, -2, 3, 40, 500));
  for (int i = 0; i < 8; i++) printf("case %d\n", classify(i));
  int v[] = {5, -3, 99, 0, 42, -77, 8};
  qsort(v, 7, sizeof *v, cmp);
  for (int i = 0; i < 7; i++) printf("sorted %d\n", v[i]);
  struct point p = {100000, -7, 'q'}, *h = malloc(sizeof p);
  if (!h) return 1;
  *h = p;
  printf("struct %d %d %c\n", h->x, h->y, h->tag);
  free(h);
  char buf[16];
  strcpy(buf, "hello m68k");
  printf("str %s %u\n", buf, (unsigned)strlen(buf));
  return 0;
}
