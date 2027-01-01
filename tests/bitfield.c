/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Bit-fields change only their own bits, and nested loops step through memory */
extern void abort(void);
typedef unsigned u;
struct a { u size : 24, tag : 4, rest : 4; u lo : 3, mid : 9, hi : 20; };
struct b { unsigned short x : 5, y : 6, z : 5; unsigned char c; u w : 7, v : 18, t : 7; };
struct a A[4];
struct b B[4];
u sum;
#define N __attribute__((noinline))
N void mix(u v) { sum = (sum << 5 | sum >> 27) + v; }
N void tag(struct a *p) { p->tag = 4; }
N void tagv(struct a *p, u v) { p->tag = v; p->rest = v >> 3; }
N void mid(struct a *p, u v) { p->mid = v; p->hi += v; }
N void size(struct a *p, u v) { p->size = v; p->lo ^= v; }
N void shorts(struct b *p, u v) { p->x = v; p->y = v >> 2; p->z = 9; }
N void longs(struct b *p, u v) { p->w = 77; p->v = v; p->t = v >> 9; }
N u swapped(u *p, u *q, u v) { // the store to q can change *p
  u old = *p;
  *q = v;
  *p = (old & ~0xf0u) | 0x40;
  return *q;
}
N void masks(u *p, u v) {
  p[0] = (p[0] & 0xff0fffff) | 0x00500000;
  p[1] = (p[1] & 0xf00fffff) | (v & 0x0ff00000);
  p[2] = (p[2] & 0xffe007ff) | (v & 0x001ff800);
  p[3] = (p[3] & 0x0fffffff) | (v << 28);
}
N u table(unsigned short (*t)[7], int rows, u limit, u count) {
  u s = 0;
  for (int i = 0; i < rows; i++) {
    for (int k = 0; k < 7; k++)
      s += t[i][k] * (k + 1);
    s ^= t[i][i % 7];
  }
  u at = 0;
  do {
    for (int k = at % 7; k < 7; k++)
      s = s * 3 + t[at % rows][k];
    at = t[at % rows][at % 7];
  } while (at > limit && --count != 0);
  return s + count;
}
unsigned short T[9][7];
int test(void) {
  u r = 12345, m[4] = {0x12345678, 0x9abcdef0, 0x0f1e2d3c, 0xffffffff};
  for (int i = 0; i < 200; i++) {
    struct a *p = &A[i & 3];
    struct b *q = &B[i & 3];
    r = r * 1103515245 + 12345;
    u v = r >> 11;
    tagv(p, v); mid(p, v >> 1); size(p, v >> 3); if (i % 3 == 0) tag(p);
    shorts(q, v); longs(q, v >> 2); q->c += v;
    masks(m, r);
    mix(swapped(&m[i & 3], &m[(i >> 2) & 3], r));
    mix(p->size); mix(p->tag); mix(p->rest); mix(p->lo); mix(p->mid); mix(p->hi);
    mix(q->x); mix(q->y); mix(q->z); mix(q->c); mix(q->w); mix(q->v); mix(q->t);
    for (int k = 0; k < 4; k++) mix(m[k]);
    T[i % 9][i % 7] = v;
    mix(table(T, 1 + i % 9, 100, 1 + i % 13));
  }
  return sum;
}
int main(void) {
  if (test() != -1734064275) abort();
  return 0;
}
