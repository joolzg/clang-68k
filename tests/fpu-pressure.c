/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* More numbers than registers of the FPU, and conditions of both units whose flags are live at the
   same time. */
#include <stdio.h>
__attribute__((noinline)) static double f(double *p, int n) {
  double a = p[0], b = p[1], c = p[2], d = p[3], e = p[4], g = p[5], h = p[6], i = p[7], j = p[8], k = p[9],
         l = p[10], m = p[11];
  int hits = 0;
  for (int q = 0; q < n; q++) {
    if (a * b < c * d) { a += 0.5; hits++; } else b -= 0.25;
    if (!(e >= g + h)) { e += i; hits += 2; } else h += j * 0.125;
    double t = a > b ? c : d;
    if (t == k || l < m) { l += t; m -= 0.5; } else k = t;
    c = d; d = t * 0.5 + i; i = hits & 1 ? j : k; j = l * 0.0625;
  }
  return a + b * 2 + c * 3 + d * 4 + e * 5 + g * 6 + h * 7 + i * 8 + j * 9 + k * 10 + l * 11 + m * 12 + hits;
}
int main(void) {
  double p[12];
  for (int i = 0; i < 12; i++) p[i] = i * 7 % 5 - 1.5;
  for (int n = 0; n < 40; n += 3) printf("%.8g\n", f(p, n));
  return 0;
}
