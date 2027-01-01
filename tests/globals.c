/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Several accesses to the same global, which share an address in a register. */
extern void abort(void);
#define NOINLINE __attribute__((noinline))
#define CHECK(x) do { if (!(x)) abort(); } while (0)
struct s3 { int a[3]; };
struct mix { char c; short s; int i; char d[3]; long long l; };
struct s3 a3 = {{1, 2, 3}}, b3 = {{4, 5, 6}};
struct mix m1, m2 = {1, 2, 3, {4, 5, 6}, 0x123456789abcdefLL};
int arr[16], other[2];
short words[8];
unsigned char flags[4];
char big[100000];
volatile short port[4];
int *volatile where;

NOINLINE void clobber(void) { __asm__ volatile("" : : : "memory", "d0", "d1", "a0", "a1"); }
NOINLINE void copy(void) { a3 = b3; }
NOINLINE void mixed(void) { m1 = m2; }
NOINLINE void swap(void) { struct s3 t = a3; a3 = b3; b3 = t; }
/* The pointer may point into the array. */
NOINLINE int alias(int *p) {
  arr[0] = 1; *p = 7; arr[1] = arr[0]; p[1] = 9; arr[2] = arr[1] + arr[0]; return arr[2];
}
NOINLINE int calls(int n) {
  arr[4] = n; clobber(); arr[5] = arr[4] + 1; arr[6] = arr[5] + 1; clobber(); return arr[4] + arr[5] + arr[6];
}
NOINLINE void overlap(void) { arr[1] = arr[0]; arr[2] = arr[1]; arr[3] = arr[2]; }
NOINLINE void backwards(void) { words[3] = 3; words[2] = 2; words[1] = 1; words[0] = 0; }
NOINLINE void change(int n) {
  arr[0] += 5; arr[1] -= n; arr[2] &= n; arr[3] |= n; arr[4] ^= n; arr[5] = -arr[5]; arr[6]++;
}
NOINLINE void bits(int n) { flags[0] |= 4; flags[1] &= ~8; flags[2] ^= 16; flags[3] |= 1 << (n & 7); }
NOINLINE int testbits(void) { return (flags[0] & 4 ? 1 : 0) + (flags[1] & 8 ? 2 : 0) + (flags[2] & 16 ? 4 : 0); }
NOINLINE void distant(void) {
  big[0] = 1; big[1] = 2; big[32767] = 3; big[32768] = 4; big[32769] = 5; big[65536] = 6; big[99999] = 7;
}
NOINLINE void ports(void) { port[0] = 1; port[1] = port[0]; port[0] = 2; port[2] = port[0]; port[3] = port[1]; }
NOINLINE int *address(void) { arr[2] = 11; arr[3] = 12; where = &arr[2]; return &arr[3]; }
NOINLINE int branches(int n) {
  arr[0] = n; arr[1] = n;
  if (n > 3) { arr[2] = n; arr[3] = arr[0]; return arr[2] + arr[3]; }
  arr[2] = 1; arr[3] = 2;
  return arr[0] + arr[3];
}
NOINLINE int compare(void) { return arr[0] == 5 && arr[1] == 6 && arr[2] < arr[3]; }

int main(void) {
  int i;
  copy(); CHECK(a3.a[0] == 4 && a3.a[1] == 5 && a3.a[2] == 6);
  a3.a[0] = 1; a3.a[1] = 2; a3.a[2] = 3;
  swap(); CHECK(a3.a[0] == 4 && a3.a[2] == 6 && b3.a[0] == 1 && b3.a[1] == 2 && b3.a[2] == 3);
  mixed(); CHECK(m1.c == 1 && m1.s == 2 && m1.i == 3 && m1.d[2] == 6 && m1.l == 0x123456789abcdefLL);
  CHECK(alias(other) == 2);
  CHECK(alias(arr) == 16);
  CHECK(calls(10) == 33);
  arr[0] = 42; overlap(); CHECK(arr[1] == 42 && arr[2] == 42 && arr[3] == 42);
  backwards(); for (i = 0; i < 4; i++) CHECK(words[i] == i);
  for (i = 0; i < 7; i++) arr[i] = 100 + i;
  change(6);
  CHECK(arr[0] == 105 && arr[1] == 95 && arr[2] == (102 & 6) && arr[3] == (103 | 6) && arr[4] == (104 ^ 6) &&
        arr[5] == -105 && arr[6] == 107);
  flags[1] = 0xff; bits(5);
  CHECK(flags[0] == 4 && flags[1] == 0xf7 && flags[2] == 16 && flags[3] == 32 && testbits() == 5);
  distant();
  CHECK(big[0] == 1 && big[1] == 2 && big[2] == 0 && big[32767] == 3 && big[32768] == 4 && big[32769] == 5 &&
        big[65536] == 6 && big[99999] == 7);
  ports(); CHECK(port[0] == 2 && port[1] == 1 && port[2] == 2 && port[3] == 1);
  CHECK(address() == &arr[3] && where == &arr[2] && *where == 11);
  CHECK(branches(5) == 10 && branches(2) == 4);
  arr[0] = 5; arr[1] = 6; arr[2] = 7; arr[3] = 8; CHECK(compare()); arr[3] = 7; CHECK(!compare());
  return 0;
}
