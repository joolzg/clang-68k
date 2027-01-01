/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
// Global register variables: every function keeps the registers, and none restores them.
#include <stdlib.h>
#define NOINLINE __attribute__((noinline))
#define CHECK(x) do { if (!(x)) abort(); } while (0)

register unsigned short *pc __asm__("%a4");
register int code __asm__("d6");
register short word __asm__("d5");
register signed char byte __asm__("d4");

NOINLINE int busy(int a, int b, int c, int d, int e, int f, int g) {
  for (int i = 0; i < a; i++) {
    b += c ^ i; c += d * b; d ^= e + i; e += f; f -= g; g += b;
  }
  return b + c + d + e + f + g;
}
NOINLINE int step(void) {
  code = *pc++;
  word += code;
  byte--;
  return code;
}
NOINLINE void setup(unsigned short *p) { pc = p; code = 0; word = 100; byte = 3; }

int main(void) {
  volatile int one = 1;
  static unsigned short program[] = {7, 60000, 9, 4};
  setup(program);
  CHECK(step() == 7 && step() == 60000);
  int r = busy(3 * one, 2, 3, 4, 5, 6, 7);
  CHECK(pc == program + 2 && code == 60000 && word == (short)(100 + 60007) && byte == 1);
  CHECK(busy(3 * one, 2, 3, 4, 5, 6, 7) == r);
  CHECK(step() == 9 && step() == 4 && pc == program + 4 && byte == -1);
  return 0;
}
