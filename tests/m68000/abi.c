/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Calls between two object files that can come from different compilers.
   Compile it with -DPART=1 and with -DPART=2; abi.sh does all combinations. */
#include <stdarg.h>
typedef struct { char a[1]; } c1; typedef struct { char a[2]; } c2; typedef struct { char a[3]; } c3;
typedef struct { char a[4]; } c4; typedef struct { char a[8]; } c8; typedef struct { short a[1]; } s1;
typedef struct { short a[2]; } s2; typedef struct { short a[3]; } s3; typedef struct { int a[1]; } i1;
typedef struct { int a[2]; } i2; typedef struct { int a[3]; } i3; typedef struct { int a[10]; } i10;
typedef struct { float a[1]; } f1; typedef struct { float a[2]; } f2; typedef struct { double a[1]; } d1;
typedef struct { double a[2]; } d2; typedef struct { long long a[1]; } l1;
#define TYPES(X) X(c1,1) X(c2,2) X(c3,3) X(c4,4) X(c8,8) X(s1,1) X(s2,2) X(s3,3) X(i1,1) X(i2,2) X(i3,3) \
                 X(i10,10) X(f1,1) X(f2,2) X(d1,1) X(d2,2) X(l1,1)
#define DECLARE(T, N) T make_##T(int first, short second); int sum_##T(signed char x, T v, unsigned short y);
TYPES(DECLARE)
signed char sc(int x); unsigned char uc(int x); short ss(int x); unsigned short us(int x); _Bool bo(int x);
long long ll(int x, long long y); char *pt(char *p, int i); float fl(float x, double y); double db(float x, double y);
int many(signed char a, unsigned char b, short c, unsigned short d, _Bool e, long long f, char *g);
int va(int n, ...);
/* Layout of structures */
struct b1 { int a : 3; int b : 7; char c; }; struct b2 { char c; int : 0; char d; }; struct b3 { char a; int b : 9; char c; long long d : 33; char e; };
struct m1 { char c; double d; float f; long long l; char *p; };
#define LAYOUT { sizeof(struct b1), sizeof(struct b2), sizeof(struct b3), sizeof(struct m1), _Alignof(struct b1), _Alignof(struct b2), \
    _Alignof(struct b3), _Alignof(struct m1), _Alignof(double), _Alignof(long long), _Alignof(float), __BIGGEST_ALIGNMENT__ }
extern const int layout[12]; extern struct b3 bits; extern struct m1 mixed;
#if PART == 1
const int layout[12] = LAYOUT; struct b3 bits = { 1, -200, 2, 0xa5a5a5a5LL, 3 }; struct m1 mixed = { 1, 2.5, 3.5f, -4, 0 };
#define DEFINE(T, N) \
  T make_##T(int first, short second) { T v; for (int i = 0; i < N; i++) v.a[i] = first + i * second; return v; } \
  int sum_##T(signed char x, T v, unsigned short y) { int r = x + y; for (int i = 0; i < N; i++) r += (int)v.a[i]; return r; }
TYPES(DEFINE)
signed char sc(int x) { return x; }
unsigned char uc(int x) { return x; }
short ss(int x) { return x; }
unsigned short us(int x) { return x; }
_Bool bo(int x) { return x & 4; }
long long ll(int x, long long y) { return y * 2 + x; }
char *pt(char *p, int i) { return p + i; }
float fl(float x, double y) { return x + y; }
double db(float x, double y) { return x - y; }
int many(signed char a, unsigned char b, short c, unsigned short d, _Bool e, long long f, char *g)
{ return a == -3 && b == 250 && c == -1000 && d == 65000 && e == 1 && f == -0x123456789LL && *g == 'x'; }
int va(int n, ...)
{
  va_list ap; va_start(ap, n); int r = 0;
  while (n--) {
    r += va_arg(ap, int); r += va_arg(ap, long long) >> 32; r += va_arg(ap, double);
    c3 c = va_arg(ap, c3); r += c.a[2]; i3 i = va_arg(ap, i3); r += i.a[2];
  }
  va_end(ap); return r;
}
#else
int main(void)
{
  int test = 0;
#define CHECK(X) do { test++; if (!(X)) return test; } while (0)
#define USE(T, N) { T v = make_##T(5, 7); int r = 0; for (int i = 0; i < N; i++) { CHECK(v.a[i] == 5 + 7 * i); r += (int)v.a[i]; } \
                    CHECK(sum_##T(-9, v, 40000) == r + 39991); T w[2]; w[1] = make_##T(1, 1); w[0] = make_##T(2, 2); \
                    CHECK(w[0].a[N - 1] == 2 * N && w[1].a[N - 1] == N); }
  TYPES(USE)
  static const int mine[12] = LAYOUT;
  for (int i = 0; i < 12; i++) CHECK(layout[i] == mine[i]);
  CHECK(bits.a == 1 && bits.b == -200 && bits.c == 2 && bits.d == 0xa5a5a5a5LL && bits.e == 3);
  CHECK(mixed.c == 1 && mixed.d == 2.5 && mixed.f == 3.5f && mixed.l == -4 && !mixed.p);
  /* The callee need not extend small values */
  volatile int big = 0x12345fe;
  CHECK(sc(big) == -2); CHECK(uc(big) == 0xfe); CHECK(ss(big) == 0x45fe); CHECK(us(big + 0x8000) == 0xc5fe);
  CHECK(bo(big) == 1); CHECK(!bo(big + 1 - 1 - 4 - 2 + 3)  == !((0x12345fe - 3) & 4)); CHECK((sc(big) >> 1) == -1);
  CHECK(ll(-1, 0x100000000LL) == 0x1ffffffffLL);
  char t[4] = "axb"; CHECK(*pt(t, 1) == 'x');
  CHECK(fl(1.5f, 2.25) == 3.75f); CHECK(db(1.5f, 2.25) == -0.75);
  CHECK(many(-3, 250, -1000, 65000, 1, -0x123456789LL, t + 1));
  CHECK(va(2, 1, 0x500000000LL, 2.0, make_c3(1, 1), make_i3(1, 1), 10, 0x700000000LL, 3.0, make_c3(2, 2), make_i3(4, 4)) == 14 + 20 + 18);
  return 0;
}
#endif
