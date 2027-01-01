/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
// Inline assembly with 64-bit and floating-point operands in registers and
// addresses.
#include <stdlib.h>
#define NOINLINE __attribute__((noinline))
#define CHECK(x) do { if (!(x)) abort(); } while (0)
typedef long long i64;
typedef unsigned long long u64;

NOINLINE i64 negate(i64 v) {
  __asm__("neg.l %R0\n\tnegx.l %0" : "+d"(v) : : "cc");
  return v;
}
NOINLINE i64 add(i64 a, i64 b) {
  __asm__("add.l %R1,%R0\n\taddx.l %1,%0" : "+d"(a) : "d"(b) : "cc");
  return a;
}
NOINLINE i64 join(int high, int low) {
  i64 v;
  __asm__("move.l %1,%0\n\tmove.l %2,%R0" : "=&d"(v) : "r"(high), "r"(low) : "cc");
  return v;
}
NOINLINE i64 tied(i64 v, int n) {
  i64 r;
  __asm__("add.l %2,%R0" : "=d"(r) : "0"(v), "d"(n) : "cc");
  return r;
}
// MOVEM shows that the registers are consecutive: it stores in the order of the numbers.
NOINLINE void store(i64 v, int *to) {
  __asm__ volatile("move.l %0,(%1)\n\tmove.l %R0,4(%1)" : : "a"(v), "a"(to) : "memory", "cc");
}
NOINLINE u64 bits(double d) {
  u64 r;
  __asm__("move.l %R1,%R0\n\tmove.l %1,%0" : "=&d"(r) : "r"(d) : "cc");
  return r;
}
NOINLINE double flip(double d) {
  __asm__("bchg #31,%0" : "+d"(d) : : "cc");
  return d;
}
NOINLINE float flipf(float f) {
  __asm__("bchg #31,%0" : "+d"(f) : : "cc");
  return f;
}
NOINLINE int fbits(float f) {
  int r;
  __asm__("move.l %1,%0" : "=d"(r) : "a"(f) : "cc");
  return r;
}
// Many pairs at the same time, so that some are saved on the stack
NOINLINE i64 many(i64 a, i64 b, i64 c, i64 d, i64 e) {
  __asm__("addq.l #1,%R0" : "+d"(a) : : "cc");
  __asm__("addq.l #2,%R0" : "+d"(b) : : "cc");
  __asm__("addq.l #3,%R0" : "+d"(c) : : "cc");
  __asm__("addq.l #4,%R0" : "+d"(d) : : "cc");
  __asm__("addq.l #5,%R0" : "+d"(e) : : "cc");
  __asm__("" : : : "d2", "d3", "d7", "a2", "a3", "a5");
  __asm__("addq.l #1,%R0\n\taddq.l #1,%R1" : "+d"(a), "+d"(b) : : "cc");
  return a * 3 + b * 5 + c * 7 + d * 11 + e * 13;
}
int numbers[8];
NOINLINE int *address(int i) {
  int *p;
  __asm__("lea %a1,%0" : "=a"(p) : "p"(&numbers[i]));
  return p;
}
NOINLINE int load(int i) {
  int r;
  __asm__("move.l %a1,%0" : "=d"(r) : "p"(&numbers[i]), "m"(numbers) : "cc");
  return r;
}
NOINLINE void clear(int i) { __asm__("clr.l %0" : "=Q"(numbers[i]) : : "cc"); }
NOINLINE int local(int v) {
  int t[4], r;
  t[2] = v;
  __asm__("move.l %1,%0" : "=d"(r) : "Q"(t[2]) : "cc");
  return r;
}
NOINLINE void choice(char c, float f) {
  __asm__ volatile("" : : "pir"(c));
  __asm__ volatile("" : : "pmir"(f));
}

int main(void) {
  volatile int one = 1;
  CHECK(negate(0x100000000LL * one) == -0x100000000LL);
  CHECK(negate(5 * one) == -5);
  CHECK(add(0xffffffffLL * one, one) == 0x100000000LL);
  CHECK(join(0x12345678, 0x9abcdef0) == 0x123456789abcdef0LL);
  CHECK(tied(0x700000000LL + one, 41) == 0x70000002aLL);
  int two[2];
  store(0x1122334455667788LL, two);
  CHECK(two[0] == 0x11223344 && two[1] == 0x55667788);
  union { double d; u64 u; } u = {1.5};
  CHECK(bits(u.d) == u.u);
  CHECK(flip(1.5 * one) == -1.5);
  CHECK(flipf(2.5f * one) == -2.5f);
  CHECK(fbits(1.0f * one) == 0x3f800000);
  CHECK(many(one, 2, 3, 4, 5) == 3 * 3 + 5 * 5 + 6 * 7 + 8 * 11 + 10 * 13);
  for (int i = 0; i < 8; i++)
    numbers[i] = 10 + i;
  CHECK(address(3 * one) == numbers + 3);
  CHECK(load(5 * one) == 15);
  clear(2 * one);
  CHECK(numbers[2] == 0 && numbers[1] == 11 && numbers[3] == 13);
  CHECK(local(77 * one) == 77);
  choice(one, one);
  return 0;
}
