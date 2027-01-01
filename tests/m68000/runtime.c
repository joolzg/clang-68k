/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Checks the 68000 runtime with identities, and prints a checksum of results
   to compare with another compiler. */
typedef unsigned u32; typedef unsigned long long u64;
extern int puts(const char *); extern void abort(void);
static u32 seed = 12345, sum;
static u32 rnd(void) { seed = seed * 1103515245u + 12345u; return seed >> 16 | seed << 16; }
static void add(u32 x) { sum = (sum << 5 | sum >> 27) + x; }
static u32 vary(void) { u32 r = rnd(); switch (rnd() & 7) { case 0: return r & 0xff; case 1: return r & 0xffff; case 2: return r | 0x80000000; case 3: return ~0u; case 4: return 0x10000; default: return r; } }
int main(void) {
  for (int i = 0; i < 3000; i++) {
    u32 a = vary(), b = vary(); if (!b) b = 1;
    u32 q = a / b, r = a % b;
    if (r >= b || q * b + r != a) abort();
    add(q); add(r); add(a * b);
    int sa = a, sb = b; if (sb != -1) { int sq = sa / sb, sr = sa % sb; if ((u32)sq * b + sr != a) abort(); add(sq); add(sr); }
    u64 x = (u64)a << 32 | rnd(), y = (u64)(rnd() & 0xfff) << 32 | b;
    u64 Q = x / y, R = x % y; if (R >= y || Q * y + R != x) abort();
    add(Q); add(R); add((x * y) >> 32); add(x >> (a & 63)); add((x << (b & 63)) >> 32); add((long long)x >> (b & 63));
    float f = (float)(int)a; double d = (double)sb * 1.25 - f; add((int)(d / 1e6)); add(f < d); add((u32)(f / 3 < 0 ? 1 : f / 3)); add((long long)(d * 1000) >> 8);
    short s = a, t = b; if (t && !(t == -1)) { add(s / t); add(s % t); } add(s * t);
    unsigned char c = a, e = b; if (e) add(c / e + c % e);
  }
  char buf[9]; for (int i = 0; i < 8; i++) buf[i] = "0123456789abcdef"[sum >> (28 - 4 * i) & 15];
  buf[8] = 0; puts(buf); return 0;
}
