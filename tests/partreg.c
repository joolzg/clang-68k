/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* A write to the low byte or word of a register must keep the rest of it, and the compiler must not
   believe that the rest is free. They gave wrong results before patch 0030. */
extern void abort(void);
#define NOINLINE __attribute__((noinline))
#define CHECK(x) do { if (!(x)) abort(); } while (0)
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned u32; typedef unsigned long long u64;

/* A constant for the low byte or word: MOVEQ clears the rest. */
NOINLINE u32 byte(u32 x, u8 n) { return (u8)(1 << (n & 7)) | x << 10; }
NOINLINE u32 word(u32 x, u16 n) { return (u16)(1 << (n & 15)) | x << 18; }

/* AND.W must not be done in the register whose low byte is replaced. */
int limit[8] = {-95, -4, 2, 798205074, -1138755333, 134217728, -2110688757, 256};
int values[8] = {243, -244, 32169761, -200, 2, -711800834, -3, -16940};
u32 g = -36706; long long o = 893751352; short y = -11524;
NOINLINE void loop(void) {
  u64 last = 0;
  for (int i = 0; i < 5; i++) {
    last = values[last & 7];
    g = o | ((y >= limit[last & 7]) | (u64)(u16)((u16)g << 8));
  }
}

/* A copy to the low word that is moved to another place because of the flags. */
NOINLINE int f(u16 a, u64 b, signed char c) { return (a + b) | c; }
NOINLINE u64 negate(u64 z) { return -z; }
int five = 71; int out;
NOINLINE void copies(int v) {
  u64 zero = negate(0);
  for (int i = 0; i < 40; i++)
    v = f(1 == zero, (u64)five << 16 | (u64)five >> 48, v == 0 ? 0 : 1 / v);
  out = v;
}

int main(void) {
  CHECK(byte(0x12345678, 3) == 0xd159e008 && byte(1, 7) == 0x480);
  CHECK(word(0x12345678, 5) == 0x59e00020 && word(1, 15) == 0x48000);
  loop(); CHECK(g == 0x3545b838);
  copies(-43); CHECK(out == 71 << 16);
  return 0;
}
