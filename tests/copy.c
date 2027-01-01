/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* memcpy, memmove and memset of constant size, and unaligned accesses */
extern void abort(void);
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;
#define NOINLINE __attribute__((noinline))
#define AREA 700

static union { u8 b[AREA]; u32 l[AREA / 4]; } from, to, want, source, target;

static u8 pattern(int i) { return i * 7 + (i >> 5) + 1; }

NOINLINE void init(void) {
  int i;
  for (i = 0; i < AREA; i++) {
    from.b[i] = source.b[i] = pattern(i);
    target.b[i] = 0xA0 ^ i;
  }
}

/* The part of the memory that is in use */
static int area = AREA;

NOINLINE void reset(void) {
  int i;
  for (i = 0; i < area / 4; i++)
    to.l[i] = want.l[i] = target.l[i];
}

NOINLINE void check(void) {
  int i;
  for (i = 0; i < area / 4; i++)
    if (to.l[i] != want.l[i] || from.l[i] != source.l[i])
      abort();
}

/* The copy that the result is compared with, byte by byte */
NOINLINE void slow(volatile u8 *d, const volatile u8 *s, int n) {
  static u8 tmp[AREA];
  int i;
  for (i = 0; i < n; i++)
    ((volatile u8 *)tmp)[i] = s[i];
  for (i = 0; i < n; i++)
    d[i] = tmp[i];
}
NOINLINE void slowset(volatile u8 *d, int v, int n) {
  while (n--)
    *d++ = v;
}

/* T gives the alignment that the compiler knows. */
#define FUNCS(T, n)                                                            \
  NOINLINE void cpy_##T##n(T *d, const T *s) { __builtin_memcpy(d, s, n); }    \
  NOINLINE void mov_##T##n(T *d, const T *s) { __builtin_memmove(d, s, n); }   \
  NOINLINE void zer_##T##n(T *d) { __builtin_memset(d, 0, n); }                \
  NOINLINE void con_##T##n(T *d) { __builtin_memset(d, 0xC5, n); }             \
  NOINLINE void set_##T##n(T *d, int v) { __builtin_memset(d, v, n); }         \
  NOINLINE T *two_##T##n(T *d, const T *s) {                                   \
    __builtin_memcpy(d, s, n);                                                 \
    __builtin_memset((u8 *)d + n, s[0], n);                                    \
    return d;                                                                  \
  }

#define TEST(T, n)                                                             \
  for (d = 0; d < 4; d += sizeof(T))                                           \
    for (s = 0; s < 4; s += sizeof(T)) {                                       \
      reset();                                                                 \
      cpy_##T##n((T *)(to.b + 8 + d), (T *)(from.b + 8 + s));                  \
      slow(want.b + 8 + d, from.b + 8 + s, n);                                 \
      check();                                                                 \
      reset();                                                                 \
      if (two_##T##n((T *)(to.b + 8 + d), (T *)(from.b + 8 + s)) !=            \
          (T *)(to.b + 8 + d))                                                 \
        abort();                                                               \
      slow(want.b + 8 + d, from.b + 8 + s, n);                                 \
      slowset(want.b + 8 + d + n, *(T *)(from.b + 8 + s), n);                  \
      check();                                                                 \
      reset();                                                                 \
      zer_##T##n((T *)(to.b + 8 + d));                                         \
      slowset(want.b + 8 + d, 0, n);                                           \
      check();                                                                 \
      reset();                                                                 \
      con_##T##n((T *)(to.b + 8 + d));                                         \
      slowset(want.b + 8 + d, 0xC5, n);                                        \
      check();                                                                 \
      reset();                                                                 \
      set_##T##n((T *)(to.b + 8 + d), 0x1234 + s);                             \
      slowset(want.b + 8 + d, 0x34 + s, n);                                    \
      check();                                                                 \
    }                                                                          \
  /* overlapping in both directions */                                         \
  for (d = 0; d < 24; d += 3 * sizeof(T))                                      \
    for (s = 0; s < 24; s += 5 * sizeof(T)) {                                  \
      reset();                                                                 \
      mov_##T##n((T *)(to.b + 8 + d), (T *)(to.b + 8 + s));                    \
      slow(want.b + 8 + d, want.b + 8 + s, n);                                 \
      check();                                                                 \
    }

#define EACH(X, T)                                                             \
  X(T, 1) X(T, 2) X(T, 3) X(T, 4) X(T, 5) X(T, 6) X(T, 7) X(T, 8) X(T, 9)     \
  X(T, 10) X(T, 11) X(T, 12) X(T, 13) X(T, 15) X(T, 16) X(T, 17) X(T, 18)     \
  X(T, 19) X(T, 20) X(T, 23) X(T, 24) X(T, 31) X(T, 32) X(T, 33) X(T, 34)     \
  X(T, 35) X(T, 36) X(T, 37) X(T, 39) X(T, 40) X(T, 43) X(T, 64) X(T, 100)    \
  X(T, 127) X(T, 255) X(T, 256) X(T, 257) X(T, 260) X(T, 300)

EACH(FUNCS, u8)
EACH(FUNCS, u16)

/* one function each, or the compiler needs too long */
#define RUN(T, n) NOINLINE void run_##T##n(void) { int d, s; area = 2 * n + 44; TEST(T, n) }
EACH(RUN, u8)
EACH(RUN, u16)
#define CALL(T, n) run_##T##n();

/* unaligned accesses */
#define ACCESS(T)                                                              \
  typedef struct __attribute__((packed)) { u8 x; T v; } P##T;                  \
  NOINLINE T get_##T(const void *p) { T v; __builtin_memcpy(&v, p, sizeof v); return v; } \
  NOINLINE void put_##T(void *p, T v) { __builtin_memcpy(p, &v, sizeof v); }   \
  NOINLINE T gets_##T(const P##T *p) { return p->v; }                          \
  NOINLINE T puts_##T(P##T *p, T v) { p->v = v; return v; }                    \
  NOINLINE T adds_##T(P##T *p, T v) { return p->v += v; }                      \
  NOINLINE void copy_##T(P##T *p, const P##T *q) { p->v = q->v; }              \
  NOINLINE void swap_##T(P##T *p, P##T *q) { T v = p->v; p->v = q->v; q->v = v; } \
  NOINLINE void const_##T(P##T *p) { p->v = (T)0x123456789ABCDEF0ull; }        \
  NOINLINE T sum_##T(const P##T *p, int n) { T v = 0; while (n--) v = v * 3 + p++->v; return v; }
ACCESS(u16)
ACCESS(u32)
ACCESS(u64)
typedef short s16;
ACCESS(s16)
typedef float f32;
typedef double f64;
NOINLINE f32 get_f32(const void *p) { f32 v; __builtin_memcpy(&v, p, 4); return v; }
NOINLINE f64 get_f64(const void *p) { f64 v; __builtin_memcpy(&v, p, 8); return v; }
NOINLINE void put_f64(void *p, f64 v) { __builtin_memcpy(p, &v, 8); }
NOINLINE int wide(const Ps16 *p) { return p->v; }
NOINLINE u32 uwide(const Pu16 *p) { return p->v; }
NOINLINE void narrow(Pu16 *p, u32 v) { p->v = v; }

static u64 slowget(const u8 *p, int n) {
  u64 v = 0;
  while (n--)
    v = v << 8 | *(const volatile u8 *)p++;
  return v;
}

#define CHECK_ACCESS(T)                                                        \
  for (d = 0; d < 4; d++) {                                                    \
    P##T *p = (P##T *)(to.b + 20 + d), *q = (P##T *)(to.b + 40 + (d ^ 1));     \
    int n = sizeof(T), i;                                                      \
    T a = (T)slowget(from.b + 60 + d, n), b, sum = 0;                          \
    reset();                                                                   \
    if (get_##T(from.b + 60 + d) != a || gets_##T((P##T *)(from.b + 59 + d)) != a) \
      abort();                                                                 \
    put_##T(to.b + 60 + d, a);                                                 \
    slow(want.b + 60 + d, from.b + 60 + d, n);                                 \
    check();                                                                   \
    if (puts_##T(p, a) != a)                                                   \
      abort();                                                                 \
    slow(want.b + 21 + d, from.b + 60 + d, n);                                 \
    check();                                                                   \
    copy_##T(q, p);                                                            \
    slow(want.b + 41 + (d ^ 1), from.b + 60 + d, n);                           \
    check();                                                                   \
    b = adds_##T(q, 0x1F0);                                                    \
    if (b != (T)(a + 0x1F0) || (T)slowget(to.b + 41 + (d ^ 1), n) != b)        \
      abort();                                                                 \
    swap_##T(p, q);                                                            \
    if ((T)slowget(to.b + 21 + d, n) != b || (T)slowget(to.b + 41 + (d ^ 1), n) != a) \
      abort();                                                                 \
    const_##T(p);                                                              \
    if ((T)slowget(to.b + 21 + d, n) != (T)0x123456789ABCDEF0ull)              \
      abort();                                                                 \
    for (i = 0; i < 9; i++)                                                    \
      sum = sum * 3 + (T)slowget(from.b + 71 + d + i * (n + 1), n);            \
    if (sum_##T((P##T *)(from.b + 70 + d), 9) != sum)                          \
      abort();                                                                 \
  }

/* words and longs from single bytes */
NOINLINE u16 be16(const u8 *p) { return p[0] << 8 | p[1]; }
NOINLINE u16 le16(const u8 *p) { return p[1] << 8 | p[0]; }
NOINLINE u32 be32(const u8 *p) { return (u32)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }
NOINLINE u32 le32(const u8 *p) { return p[0] | p[1] << 8 | p[2] << 16 | (u32)p[3] << 24; }
NOINLINE u32 be24(const u8 *p) { return p[0] << 16 | p[1] << 8 | p[2]; }
NOINLINE u32 signedtop(const signed char *p) { return p[0] << 24 | (p[1] & 255) << 16 | (p[2] & 255) << 8 | (p[3] & 255); }
NOINLINE u32 signedlow(const signed char *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
NOINLINE u32 twice(const u8 *p) { return (u32)p[0] << 24 | p[1] << 16 | p[1] << 8 | p[0]; }
NOINLINE u32 args(u8 a, u8 b, u8 c, u8 d) { return (u32)a << 24 | b << 16 | c << 8 | d; }
NOINLINE u32 longs(u32 a, u32 b, u32 c, u32 d) { return a << 24 | b << 16 | c << 8 | d; }
NOINLINE u32 words(u16 a, u16 b) { return (u32)a << 16 | b; }
NOINLINE u32 swords(short a, short b) { return (u32)a << 16 | b; }
NOINLINE u16 bytes(u8 a, u8 b) { return a << 8 | b; }
NOINLINE u32 keep(const u8 *p, u32 *q) {
  u32 a = p[0], b = p[1];
  *q = a + b;
  return a << 24 | b << 16 | p[2] << 8 | p[3];
}
NOINLINE u16 bswap16(u16 x) { return __builtin_bswap16(x); }
NOINLINE u32 bswap32(u32 x) { return __builtin_bswap32(x); }
NOINLINE u64 bswap64(u64 x) { return __builtin_bswap64(x); }
NOINLINE u32 half(u32 x) { return x << 16 | x >> 16; }
NOINLINE u32 loadswap(const void *p) { return __builtin_bswap32(get_u32(p)); }

NOINLINE void combine(void) {
  static const u8 b[] = {0x91, 0xA2, 0xB3, 0xC4, 0xD5, 0xE6, 0xF7, 0x88};
  u32 sum;
  if (be16(b + 1) != 0xA2B3 || le16(b + 1) != 0xB3A2)
    abort();
  if (be32(b) != 0x91A2B3C4 || be32(b + 1) != 0xA2B3C4D5)
    abort();
  if (le32(b) != 0xC4B3A291 || le32(b + 1) != 0xD5C4B3A2)
    abort();
  if (be24(b) != 0x91A2B3 || twice(b) != 0x91A2A291)
    abort();
  if (signedtop((signed char *)b) != 0x91A2B3C4)
    abort();
  if (signedlow((signed char *)b) != 0xFFFFFFC4)
    abort();
  if (args(0x91, 0xA2, 0xB3, 0xC4) != 0x91A2B3C4)
    abort();
  if (longs(0x191, 0x1A2, 0x1B3, 0x1C4) != (0x91000000 | 0x1A20000 | 0x1B300 | 0x1C4))
    abort();
  if (words(0x91A2, 0xB3C4) != 0x91A2B3C4 || swords(0x11A2, -3) != 0xFFFFFFFD)
    abort();
  if (bytes(0x91, 0xA2) != 0x91A2)
    abort();
  if (keep(b, &sum) != 0x91A2B3C4 || sum != 0x133)
    abort();
  if (bswap16(0x91A2) != 0xA291 || bswap32(0x91A2B3C4) != 0xC4B3A291)
    abort();
  if (bswap64(0x91A2B3C4D5E6F788ull) != 0x88F7E6D5C4B3A291ull)
    abort();
  if (half(0x91A2B3C4) != 0xB3C491A2 || loadswap(b + 1) != 0xD5C4B3A2)
    abort();
}

/* copies between objects, and of a string */
struct s { u8 b[21]; };
struct w { u16 b[13]; };
static struct s gs, gt;
static struct w gw, gx;
NOINLINE void use(void *a, void *b) { __asm__ volatile("" : : : "memory"); }
NOINLINE struct s bys(struct s a, struct w b) { a.b[3] += b.b[2]; return a; }
NOINLINE void objects(void) {
  struct s ls;
  struct w lw = {{0}};
  char text[24] = "hello, world";
  int i;
  for (i = 0; i < 21; i++)
    gs.b[i] = pattern(i);
  for (i = 0; i < 13; i++)
    gw.b[i] = pattern(i) * 257;
  gt = gs;
  gx = gw;
  use(&gt, &gx);
  ls = gt;
  use(&ls, &lw);
  for (i = 0; i < 13; i++)
    if (lw.b[i])
      abort();
  lw = gx;
  ls = bys(ls, lw);
  for (i = 0; i < 21; i++)
    if (ls.b[i] != (u8)(pattern(i) + (i == 3 ? pattern(2) : 0)))
      abort();
  for (i = 0; i < 13; i++)
    if (gx.b[i] != pattern(i) * 257 || lw.b[i] != gx.b[i])
      abort();
  use(text, text);
  if (text[0] != 'h' || text[11] != 'd')
    abort();
  for (i = 12; i < 24; i++)
    if (text[i])
      abort();
}

int main(void) {
  int d;
  init();
  EACH(CALL, u8)
  EACH(CALL, u16)
  area = 200;
  reset();
  CHECK_ACCESS(u16)
  CHECK_ACCESS(s16)
  CHECK_ACCESS(u32)
  CHECK_ACCESS(u64)
  for (d = 0; d < 2; d++) {
    reset();
    put_f64(to.b + 8 + d, 1234.5);
    if (get_f64(to.b + 8 + d) != 1234.5)
      abort();
    to.b[30 + d] = 0x40, to.b[31 + d] = 0x20, to.b[32 + d] = to.b[33 + d] = 0;
    if (get_f32(to.b + 30 + d) != 2.5f)
      abort();
    to.b[51 + d] = 0x91, to.b[52 + d] = 0xA2;
    if (wide((Ps16 *)(to.b + 50 + d)) != (int)0xFFFF91A2 ||
        uwide((Pu16 *)(to.b + 50 + d)) != 0x91A2)
      abort();
    narrow((Pu16 *)(to.b + 50 + d), 0x12345678);
    if (to.b[50 + d] != (u8)(0xA0 ^ (50 + d)) || to.b[51 + d] != 0x56 ||
        to.b[52 + d] != 0x78 || to.b[53 + d] != (u8)(0xA0 ^ (53 + d)))
      abort();
  }
  combine();
  objects();
  return 0;
}
