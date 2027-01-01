/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* An asm statement changes the condition codes, with or without "cc" in its list of clobbers, as with gcc.
   A comparison before it must not be used behind it. */
extern void abort(void);
#define NOINLINE __attribute__((noinline))
#define CHECK(x) do { if (!(x)) abort(); } while (0)

#define TEST(name, clobber) \
  NOINLINE int name(int a, int b, int r) { \
    int d = a ^ b; \
    __asm__("add.l %1,%0" : "+d"(r) : "d"(d) clobber); \
    return d < 0 ? -r : r; \
  }
TEST(implied, )
TEST(explicit, : "cc")

/* As in Doom: the sign of a product of 32 bits */
static inline unsigned mulu(unsigned short a, unsigned short b) {
  unsigned r = a;
  __asm__("mulu.w %1,%0" : "+d"(r) : "d"(b));
  return r;
}
static inline int product(int a, int b) {
  unsigned x = __builtin_labs(a), y = __builtin_labs(b);
  unsigned r = mulu(y, x >> 16) + ((mulu(y, x) + ((a ^ b) >> 31 & 0xffff)) >> 16);
  return (a ^ b) < 0 ? -r : r;
}
int vx, vy, vs, vc, z;
NOINLINE int project(int *t) {
  int x = t[0] - vx, y = t[1] - vy;
  z = product(x, vc) + product(y, vs);
  if (z < 100 || z > 0x5000000) return 0;
  int r = product(y, vc) - product(x, vs);
  if (__builtin_labs(r) > z << 2) return 1;
  return r;
}
static int check(int x, int y, int c, int s) {
  int t[2] = {x + 7, y - 9};
  vx = 7; vy = -9; vc = c; vs = s;
  return project(t);
}

int main(void) {
  CHECK(implied(5, 3, 100) == 106 && implied(-1, 0, 100) == -99 && implied(-1, 0, -100) == 101 && implied(1, 2, -100) == -97);
  CHECK(explicit(5, 3, 100) == 106 && explicit(-1, 0, 100) == -99 && explicit(-1, 0, -100) == 101 && explicit(1, 2, -100) == -97);
  CHECK(check(0x30000, 0x50000, 0x8000, 0x4000) == 0x28000 - 0xc000 && z == 0x18000 + 0x14000);
  CHECK(check(0x30000, -0x50000, 0x8000, -0x4000) == -0x28000 + 0xc000 && z == 0x18000 + 0x14000);
  CHECK(check(-0x30000, 0x50000, -0x8000, 0x4000) == -0x28000 + 0xc000 && z == 0x18000 + 0x14000);
  CHECK(check(0x30000, 0x50000, 0x8000, -0x4000) == 1 && z == 0x18000 - 0x14000);
  CHECK(check(-0x30000, 0x50000, 0x4000, 0x8000) == 0x14000 + 0x18000 && z == -0xc000 + 0x28000);
  return 0;
}
