/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Loops that end with dbra or dbcc, with counters around the limits of 16 bits
   and with more than one way out. Returns 0 if all results are right. */
typedef unsigned short u16;
typedef unsigned long u32;
#define NOINLINE __attribute__((noinline))

NOINLINE u32 count(u32 n, volatile u32 *steps) {
  u32 s = 0;
  do {
    s++;
    *steps = s;
  } while (--n);
  return s;
}

/* Another block follows the loop, so that it ends with a branch. */
NOINLINE u32 count_or(u32 n, int kind, volatile u32 *steps) {
  u32 s = 0;
  if (kind) {
    do {
      s += 2;
      *steps = s;
    } while (--n);
    return s + 1;
  }
  do {
    s++;
    *steps = s;
  } while (--n);
  *steps = 0;
  return s;
}

/* The counter is the second condition, as in zlib. */
NOINLINE u32 chain(u32 limit, u32 n, volatile u32 *step) {
  u32 s = 0;
  do {
    s += *step;
  } while (s < limit && --n != 0);
  return s;
}

NOINLINE u32 chain_or(u32 limit, u32 n, volatile u32 *step) {
  u32 s = 0;
  for (;;) {
    s += *step;
    if (s == limit || --n == 0)
      return s * 2;
  }
}

/* The ways out have different results. */
NOINLINE long find(const volatile char *p, u32 n, char c) {
  const volatile char *start = p;
  do {
    if (*p == c)
      return p - start;
    p++;
  } while (--n);
  return -1;
}

NOINLINE int find_short(const volatile char *p, short n, char c) {
  while (n--)
    if (*p++ == c)
      return n;
  return -2;
}

/* A test that is not for equality */
NOINLINE u32 until_negative(const volatile short *p, u32 n) {
  u32 s = 0;
  do {
    short v = *p++;
    if (v < 0)
      return s;
    s += v;
  } while (--n);
  return s + 1000000;
}

/* A list in a table of 16-bit indexes, as in zlib: each one is needed with 32
   bits for the address and the comparison. */
NOINLINE u32 follow(const u16 *next, u32 at, u32 mask, u32 limit, u32 n,
                    const char *bytes, char c) {
  do {
    if (bytes[at & 127] == c && bytes[(at + 1) & 127] == c)
      return at + 1000000;
  } while ((at = next[at & mask]) > limit && --n != 0);
  return at;
}

static char text[200];
static u16 links[256];
static short numbers[200];

int main(void) {
  static const u32 sizes[] = {1,     2,      3,      65535,  65536, 65537,
                              65538, 131071, 131072, 131073, 200001};
  volatile u32 v;
  unsigned i;
  for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
    u32 n = sizes[i];
    if (count(n, &v) != n || v != n)
      return 1;
    if (count_or(n, 0, &v) != n || v != 0)
      return 2;
    if (count_or(n, 1, &v) != 2 * n + 1 || v != 2 * n)
      return 3;
    v = 1;
    if (chain(0xffffffff, n, &v) != n || chain(n, 0xffffffff, &v) != n ||
        chain(n, n, &v) != n || chain(n, n + 1, &v) != n ||
        chain(n + 1, n, &v) != n || chain(n, 0, &v) != n)
      return 4;
    if (chain_or(0, n, &v) != 2 * n || chain_or(n, 0, &v) != 2 * n ||
        chain_or(n, n + 1, &v) != 2 * n || chain_or(n + 1, n, &v) != 2 * n)
      return 5;
  }
  for (i = 0; i < 200; i++) {
    text[i] = i + 1;
    numbers[i] = i;
  }
  for (i = 0; i < 200; i++) {
    if (find(text, 200, i + 1) != (long)i || find(text, i + 1, i + 1) != (long)i ||
        (i && find(text, i, i + 1) != -1))
      return 6;
    if (find_short(text, 200, i + 1) != 199 - (int)i ||
        find_short(text, i, i + 1) != -2)
      return 7;
  }
  for (i = 1; i < 200; i++) {
    u32 sum = (u32)i * (i - 1) / 2;
    numbers[i] = -1;
    if (until_negative(numbers, 200) != sum ||
        until_negative(numbers, i + 1) != sum ||
        until_negative(numbers, i) != sum + 1000000)
      return 8;
    numbers[i] = i;
  }
  /* Values from 0xff00 down, so that the upper bit of the word is set */
  for (i = 0; i < 256; i++)
    links[i] = 0xff00 + ((i + 255) & 255);
  if (follow(links, 255, 255, 0xff00, 1000, text, 0) != 0xff00 ||
      follow(links, 255, 255, 0xfe00, 100, text, 0) != 0xff00 + 155 ||
      follow(links, 0xff0a, 255, 0xff05, 100, text, 0) != 0xff05)
    return 9;
  for (i = 0; i < 128; i++)
    text[i] = i == 40 || i == 41 ? 77 : 1;
  if (follow(links, 255, 255, 0xff00, 1000, text, 77) != 0xff00 + 168 + 1000000)
    return 10;
  return 0;
}
