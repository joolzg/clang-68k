/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
#include <stdio.h>
__attribute__((noinline)) static double f(double a, float b) { return a * b + a / 3.0; }
int main(void) { printf("fp %.6f %d\n", f(2.5, 1.5f), (int)f(10, 2)); return 0; }
