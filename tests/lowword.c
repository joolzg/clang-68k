/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* A new low word in a register that keeps its high word. The result is used as an address, but an
   address register cannot do that: movea.w writes all 32 bits. */
extern void abort(void);
#define NOINLINE __attribute__((noinline))
#define CHECK(x) do { if (!(x)) abort(); } while (0)
typedef unsigned u;

char *p1, *p2, *p3;
struct big { u rows[18432]; } sets[1];

NOINLINE void select(volatile unsigned char *bank) {
  char *s = (char *)(sets + (*bank >> 1 & 1));
  p1 = s; p2 = s + 4000; p3 = s + 65536;
}
NOINLINE char *merge(u high, unsigned short low) { return (char *)((high & 0xffff0000u) | low) + 20; }
NOINLINE int load(u high, unsigned short *low) { int *p = (int *)(high << 16 | *low); return p[0] + p[2]; }
NOINLINE int store(u high, unsigned short low, int v) { int *p = (int *)(high << 16 | low); p[1] = v; *p = v + 1; return p[1]; }
NOINLINE int loop(u high, unsigned short *low, int n) {
  int sum = 0;
  while (n--) { int *p = (int *)(high << 16 | *low++); sum += p[0] * 3 + p[1]; }
  return sum;
}
NOINLINE int changed(u address, unsigned short low) {
  union { u all; unsigned short half[2]; } x = {address};
  x.half[1] = low;
  int *p = (int *)x.all;
  return p[0] + p[1];
}

/* Addresses above the first 32 KB, with a high word */
char area[0x20000];

int main(void) {
  u base = (u)sets, a = (((u)area + 0xffff) & 0xffff0000u) + 0x20;
  int *numbers = (int *)a;
  volatile unsigned char bank = 1;
  numbers[0] = 1; numbers[1] = 20; numbers[2] = 300;
  unsigned short low = a, lows[3] = {low, low, low};
  select(&bank); CHECK((u)p1 == base && (u)p2 == base + 4000 && (u)p3 == base + 65536);
  bank = 2; base += 73728;
  select(&bank); CHECK((u)p1 == base && (u)p2 == base + 4000 && (u)p3 == base + 65536);
  CHECK((u)merge(0x12345678, 0x9abc) == 0x12349ad0 && (u)merge(0xffff0000, 0x7000) == 0xffff7014);
  CHECK(load(a >> 16, &low) == 301);
  CHECK(loop(a >> 16, lows, 3) == 3 * 23);
  CHECK(changed(a & 0xffff0000u, low) == 21);
  CHECK(store(a >> 16, low, 5) == 5 && numbers[0] == 6 && numbers[1] == 5);
  return 0;
}
