/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Branches over more than 32 KB, in every direction and with every condition. The
   68000 has no long branches. */
extern void abort(void);
#define NOINLINE __attribute__((noinline))
#define CHECK(x) do { if (!(x)) abort(); } while (0)
/* 33000 bytes of NOP */
#define FAR __asm__ volatile(".rept 16500\n\tnop\n\t.endr" : : : "memory")

static int count;
NOINLINE void hit(int n) { count = count * 3 + n; }

NOINLINE int forward(int a, int b) {
  if (a == b) { hit(1); FAR; hit(2); }
  return count;
}
NOINLINE void signedcompare(int a, int b) {
  if (a < b) { hit(1); FAR; hit(2); } else { hit(3); }
}
NOINLINE void unsignedcompare(unsigned a, unsigned b) {
  if (a > b) { hit(1); FAR; hit(2); } else { hit(4); }
}
/* The loop is longer than a branch can reach, with a counter for DBRA. */
NOINLINE int loop(unsigned short n) {
  int s = 0;
  do { hit(1); FAR; s += n; } while (n--);
  return s;
}
NOINLINE int whileloop(int n) {
  int s = 0;
  while (n > 0) { hit(2); if (n == 3) { n -= 2; continue; } FAR; s += n--; }
  return s;
}

int main(void) {
  CHECK(forward(1, 2) == 0 && forward(3, 3) == 5);
  count = 0; signedcompare(-1, 1); CHECK(count == 5);
  count = 0; signedcompare(1, -1); CHECK(count == 3);
  count = 0; unsignedcompare(-1, 1); CHECK(count == 5);
  count = 0; unsignedcompare(1, -1); CHECK(count == 4);
  count = 0; CHECK(loop(3) == 6 && count == 40);
  count = 0; CHECK(loop(0) == 0 && count == 1);
  count = 0; CHECK(whileloop(4) == 5 && count == 26);
  return 0;
}
