/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Multiplications by constants, as shifts and additions or not, compared with a multiplication by a
   variable. */
extern void abort(void);
#define NOINLINE __attribute__((noinline))

NOINLINE short mul16(short a, short b) { return a * b; }
NOINLINE int mul32(int a, int b) { return (unsigned) a * b; }

static const int values[] = {0, 1, -1, 3, 255, 256, -256, 12345, -23456, 32767, -32768, 65535,
                             0x12345678, -0x76543210, 0x7fffffff, -0x7fffffff - 1};
#define COUNT (sizeof(values) / sizeof(values[0]))

#define TEST(N)                                                                          \
  {                                                                                      \
    unsigned i;                                                                          \
    for (i = 0; i < COUNT; i++) {                                                        \
      int v = values[i];                                                                 \
      if ((short) ((short) v * (N)) != mul16(v, N)) abort();                             \
      if ((int) ((unsigned) v * (N)) != mul32(v, N)) abort();                            \
      if ((int) ((unsigned) (short) v * (N)) != mul32((short) v, N)) abort();            \
      if ((int) ((unsigned) (unsigned short) v * (N)) != mul32((unsigned short) v, N)) abort(); \
    }                                                                                    \
  }
#define BOTH(N) TEST(N) TEST(-(N))
#define FOUR(N) BOTH(N) BOTH((N) + 1) BOTH((N) + 2) BOTH((N) + 3)
#define SIXTEEN(N) FOUR(N) FOUR((N) + 4) FOUR((N) + 8) FOUR((N) + 12)

NOINLINE void small(void) { SIXTEEN(1) SIXTEEN(17) SIXTEEN(33) SIXTEEN(49) }
NOINLINE void medium(void) { SIXTEEN(90) SIXTEEN(155) SIXTEEN(248) SIXTEEN(316) SIXTEEN(632) }
NOINLINE void large(void) {
  FOUR(1000) FOUR(1234) FOUR(4095) FOUR(21845) FOUR(28086) FOUR(32764)
  TEST(40000) TEST(65535) TEST(65537) TEST(0xff00ff) TEST(0x01010101) TEST(0x12345678) TEST(0x7fffffff)
  TEST(0x7fff0000) TEST(-0x7fffffff) TEST(-0x7fffffff - 1) TEST(1000000) TEST(100000)
}

int main(void) {
  small();
  medium();
  large();
  return 0;
}
