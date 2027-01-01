/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Loops that count down in different shapes, and conditions that are used after other changes of
   the condition codes. */
extern void abort(void);
#define NOINLINE __attribute__((noinline))
#define CHECK(x) do { if (!(x)) abort(); } while (0)

volatile unsigned char vb[4]; volatile short vs[4]; volatile int vl[4];
int out[8];

/* Tested at the top, with several ways to continue */
NOINLINE int skip(const unsigned char *p, unsigned short n) {
  int sum = 0;
  while (n--) {
    int c = *p++;
    if (c == 3) continue;
    if (c == 5) { sum += 100; continue; }
    if (c == 9) break;
    sum += c;
  }
  return sum;
}
NOINLINE int remaining(const unsigned char *p, unsigned short n) {
  while (n--) if (*p++ == 7) return n;
  return -1;
}
NOINLINE int mismatch(const char *a, const char *b) {
  int i;
  for (i = 0; i < 24; i++) if (a[i] != b[i]) return i;
  return 1000;
}
NOINLINE int nested(unsigned short n, unsigned short m) {
  int count = 0;
  while (n--) { unsigned short k = m; while (k--) { if (k == n) continue; count++; } }
  return count;
}

/* The store changes the condition codes, and the value in memory */
#define TESTS(NAME, TYPE, MEM)                                                          \
  NOINLINE int NAME##lt(TYPE x) { TYPE t = MEM[1]; MEM[1] = 0; if (t < x) return 11; out[0]++; return 22; } \
  NOINLINE int NAME##gt(TYPE x) { TYPE t = MEM[1]; MEM[1] = 0; if (t > x) return 11; out[0]++; return 22; } \
  NOINLINE int NAME##ge(TYPE x) { int r = MEM[1] >= x ? 5 : 6; MEM[1] = 0; return r + out[1]; } \
  NOINLINE int NAME##eq(TYPE x) { TYPE t = MEM[1]; MEM[1] = 1; if (t == x) return 11; out[0]++; return 22; } \
  NOINLINE int NAME##is0(void) { TYPE t = MEM[1]; MEM[1] = 1; if (t) return 11; out[0]++; return 22; } \
  NOINLINE int NAME##reg(TYPE x) { TYPE t; x += out[2]; t = MEM[1]; MEM[1] = 0; if (t < x) return 11; out[3] = x; return 22; } \
  NOINLINE int NAME##two(TYPE x) { x += out[2]; if (MEM[1] < x) { MEM[1] = 0; out[4] = x; return 11; } MEM[1] = 2; return 22; } \
  NOINLINE int NAME##neg(void) { TYPE t = MEM[1]; MEM[1] = 1; if (t > 4) return 11; out[0]++; return 22; }
TESTS(b, unsigned char, vb)
TESTS(s, short, vs)
TESTS(l, int, vl)
#define RUN(NAME, MEM)                                                                  \
  MEM[1] = 3; CHECK(NAME##lt(4) == 11); MEM[1] = 3; CHECK(NAME##lt(3) == 22);             \
  MEM[1] = 3; CHECK(NAME##lt(2) == 22); MEM[1] = 3; CHECK(NAME##gt(2) == 11);             \
  MEM[1] = 3; CHECK(NAME##gt(3) == 22); MEM[1] = 3; CHECK(NAME##gt(4) == 22);             \
  MEM[1] = 3; CHECK(NAME##ge(4) == 6); MEM[1] = 3; CHECK(NAME##ge(3) == 5);               \
  MEM[1] = 3; CHECK(NAME##ge(2) == 5); MEM[1] = 3; CHECK(NAME##eq(3) == 11);              \
  MEM[1] = 3; CHECK(NAME##eq(4) == 22); MEM[1] = 3; CHECK(NAME##is0() == 11);            \
  MEM[1] = 3; CHECK(NAME##reg(4) == 11); MEM[1] = 3; CHECK(NAME##reg(3) == 22);           \
  MEM[1] = 3; CHECK(NAME##reg(2) == 22); MEM[1] = 3; CHECK(NAME##two(4) == 11);           \
  MEM[1] = 3; CHECK(NAME##two(2) == 22);                                                 \
  MEM[1] = 0; CHECK(NAME##is0() == 22); MEM[1] = 5; CHECK(NAME##neg() == 11);            \
  MEM[1] = 4; CHECK(NAME##neg() == 22); CHECK(MEM[1] == 1)

/* Selects that overwrite the register that is tested */
NOINLINE int select1(int a, int b, int c) { a = a & 64 ? b : c; return a * 2 + b; }
NOINLINE int select2(int a, int b, int c, int d) {
  int i, r = d;
  for (i = 0; i < 5; i++) { r = r < a ? b : c; a -= r; b ^= a; c = c > d ? r : a; }
  return r + a * 3 + b * 5 + c * 7;
}
NOINLINE unsigned select3(unsigned char *p, unsigned n) {
  unsigned r = 0, last = 9;
  while (n--) { unsigned c = *p++; last = c > last ? r : c; r = r * 3 + last; }
  return r;
}

int main(void) {
  static const unsigned char data[] = {1, 3, 2, 5, 3, 4, 7, 9, 50};
  static char x[24], y[24];
  unsigned char three[] = {4, 9, 2, 2, 8, 1};
  CHECK(skip(data, 0) == 0 && skip(data, 1) == 1 && skip(data, 2) == 1 && skip(data, 4) == 103);
  CHECK(skip(data, 7) == 114 && skip(data, 9) == 114);
  CHECK(remaining(data, 9) == 2 && remaining(data, 6) == -1 && remaining(data, 0) == -1);
  CHECK(mismatch(x, y) == 1000); y[23] = 1; CHECK(mismatch(x, y) == 23); y[0] = 1; CHECK(mismatch(x, y) == 0);
  CHECK(nested(4, 6) == 20 && nested(0, 9) == 0 && nested(3, 0) == 0);
  RUN(b, vb); RUN(s, vs); RUN(l, vl);
  CHECK(select1(64, 3, 5) == 9 && select1(63, 3, 5) == 13);
  CHECK(select2(10, 7, 3, 1) == 1 && select2(-4, 2, 9, 0) == -170);
  CHECK(select3(three, 6) == 1825u);
  return 0;
}
