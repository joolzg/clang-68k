/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Jump tables: forwards, backwards in a loop, and in a function of more than 32 KB; results in a straight line */
extern void abort(void);
static int trace;
__attribute__((noinline)) static int forward(unsigned char c) {
  switch (c) {
  case 3: trace += 1; return 30;
  case 4: trace += 2; return 41;
  case 5: trace ^= 3; return 52;
  case 6: trace -= 4; return 63;
  case 7: trace |= 5; return 74;
  case 9: trace *= 6; return 95;
  case 10: trace += 7; return 106;
  }
  return -1;
}
/* The interpreter jumps back to cases before the table. */
__attribute__((noinline)) static int interpret(const signed char *p) {
  int a = 0, b = 1;
  for (;;)
    switch (*p++) {
    case 0: return a;
    case 1: a += b; break;
    case 2: b += a; break;
    case 3: a <<= 1; break;
    case 4: b ^= a; break;
    case 5: a -= *p++; break;
    case 6: { int t = a; a = b; b = t; break; }
    case 7: if (a < 1000) p -= 5; break;
    default: abort();
    }
}
__attribute__((noinline)) static long wide(long long v) {
  switch (v) {
  case -2: return trace + 5;
  case -1: return trace * 3;
  case 0: return trace ^ 7;
  case 1: return trace - 9;
  case 2: return trace | 1;
  case 3: return trace & 12;
  }
  return 1;
}
#define FILL __asm__ volatile(".space 9000, 0x4e\n\t.balign 2" : : : "memory");
__attribute__((noinline)) static int large(int i) {
  int r = 0;
  if (i > 100) { FILL }
  for (; i >= 0; i--)
    switch (i) {
    case 0: r += trace; if (i) { FILL } break;
    case 1: r ^= 0x55; if (r == 12345678) { FILL } break;
    case 2: r += 7; if (r == 12345679) { FILL } break;
    case 3: r *= 3; if (r == 12345680) { FILL } break;
    case 4: r -= 1; if (r == 12345681) { FILL } break;
    case 5: r += 100; if (r == 12345682) { FILL } break;
    case 6: r ^= 1; break;
    }
  return r;
}
/* The results are a straight line, which also goes through the default result or misses it. */
__attribute__((noinline)) static unsigned short line(unsigned char n) {
  switch (n) {
  case 1: return 40;
  case 2: return 80;
  case 3: return 120;
  }
  return 0;
}
__attribute__((noinline)) static long raised(short n) {
  switch (n) {
  case 1: return 107;
  case 2: return 207;
  case 3: return 307;
  case 4: return 407;
  }
  return 7;
}
__attribute__((noinline)) static int down(signed char n) {
  switch (n) {
  case 1: return -3;
  case 2: return -6;
  case 3: return -9;
  }
  return 0;
}
__attribute__((noinline)) static unsigned char byte(long n) {
  switch (n) {
  case 1: return 100;
  case 2: return 200;
  case 3: return 44;
  case 4: return 144;
  }
  return 0;
}
__attribute__((noinline)) static int same(int n) {
  switch (n) {
  case 1: return 9;
  case 2: return 9;
  case 3: return 9;
  }
  return 9;
}
__attribute__((noinline)) static unsigned short missed(unsigned char n) {
  switch (n) {
  case 1: return 40;
  case 2: return 80;
  case 3: return 120;
  }
  return 5;
}
__attribute__((noinline)) static int later(int n) {
  switch (n) {
  case 2: return 80;
  case 3: return 120;
  case 4: return 160;
  }
  return 40;
}
__attribute__((noinline)) static int longlong(long long n) {
  switch (n) {
  case 1: return 11;
  case 2: return 22;
  case 3: return 33;
  }
  return 0;
}
int main(void) {
  long n;
  static const short want[12] = {-1, -1, -1, 30, 41, 52, 63, 74, -1, 95, 106, -1};
  static const signed char program[] = {1, 2, 3, 1, 4, 7, 6, 5, 9, 0};
  int i;
  for (i = 0; i < 12; i++)
    if (forward(i) != want[i]) abort();
  if (forward(255) != -1 || trace != -11) abort();
  if (interpret(program) != 1699) abort();
  if (wide(-3) != 1 || wide(-2) != -6 || wide(-1) != -33 || wide(0) != -14 || wide(1) != -20 || wide(2) != -11 ||
      wide(3) != 4 || wide(4) != 1 || wide(0x100000000LL) != 1) abort();
  if (large(6) != 347 || large(-1) != 0) abort();
  for (n = -300; n < 300; n++) {
    unsigned char u = n;
    signed char s = n;
    if (line(n) != (u < 4 ? u * 40 : 0) || missed(n) != (u > 0 && u < 4 ? u * 40 : 5)) abort();
    if (raised(n) != (n > 0 && n < 5 ? n * 100 + 7 : 7) || down(n) != (s > 0 && s < 4 ? s * -3 : 0)) abort();
    if (byte(n) != (n > 0 && n < 5 ? (n * 100 & 255) : 0) || same(n) != 9) abort();
    if (later(n) != (n > 1 && n < 5 ? n * 40 : 40) || longlong(n) != (n > 0 && n < 4 ? n * 11 : 0)) abort();
  }
  if (byte(65537) != 0 || byte(0x1000002) != 0 || longlong(0x100000001LL) != 0) abort();
  return 0;
}
