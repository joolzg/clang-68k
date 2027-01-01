/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* All four division functions against a simple reference, with edge cases and random numbers */
typedef unsigned u; 
__attribute__((noinline)) u ref(u n, u d, u *r) { u q = 0, x = 0; for (int i = 31; i >= 0; i--) { u top = x >> 31; x = x << 1 | (n >> i & 1); if (top || x >= d) { x -= d; q |= 1u << i; } } *r = x; return q; }
static u seed = 12345; static u rnd(void) { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
static const u e[] = {0, 1, 2, 3, 7, 0xff, 0x100, 0x7fff, 0x8000, 0xffff, 0x10000, 0x10001, 0x1ffff, 0x20000, 0xffffff, 0x1000000, 0x7fffffff, 0x80000000, 0x80000001, 0xfffeffff, 0xffff0000, 0xffff0001, 0xfffffffe, 0xffffffff};
#define N (sizeof e / sizeof *e)
static int check(volatile u a, volatile u b) {
  u r, q = ref(a, b, &r); if (a / b != q || a % b != r) return 1;
  int n = a, d = b; u m = n < 0 ? -a : a, k = d < 0 ? -b : b; q = ref(m, k, &r); if ((n < 0) != (d < 0)) q = -q; if (n < 0) r = -r;
  return (u)(n / d) != q || (u)(n % d) != r; }
int main(void) {
  for (u i = 0; i < N; i++) for (u j = 1; j < N; j++) if (!(e[i] == 0x80000000 && e[j] == 0xffffffff) && check(e[i], e[j])) return 1;
  for (u i = 0; i < 500; i++) { u a = rnd() >> (rnd() & 31), b = rnd() >> (rnd() & 31); if (!b) continue; if (check(a, b)) return 2;
    u q = rnd() & 0xffff; a = b * q; if (check(a, b) || check(a - 1, b)) return 3; }
  return 0; }
