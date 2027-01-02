/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Variables in memory that are read and stepped, bytes that are loaded through an index, and loops that need the
   counter for something else too. Returns 0 if all results are right. */
extern void abort(void);
#define NI __attribute__((noinline))
struct s { int x, n; unsigned char *b; int a[8]; short h; };
static unsigned char buf[300];
static volatile int vol;
int global;

NI static void put(struct s *s, int c) { s->b[s->n++] = c; s->b[s->n++] = c >> 8; }
NI static int down(struct s *s) { return s->n--; }
NI static int by8(struct s *s, int i) { int o = s->a[i]; s->a[i] = o + 8; return o; }
NI static int by9(struct s *s, int i) { int o = s->a[i]; s->a[i] = o - 9; return o; }
NI static int carry(struct s *s) { int o = s->n; s->n = o + 1; return o + 1 < o ? 3 : s->n == 0 ? 5 : 7; }
NI static int negative(struct s *s) { int o = s->n--; return s->n < 0 ? o + 100 : o; }
/* The store in between can change the variable, or the address. */
NI static int alias(struct s *s, int *p) { int o = s->n; *p = 50; s->n = o + 1; return o + *p; }
NI static int moved(struct s **p) { struct s *s = *p; int o = s->n; *p = s + 1; (*p)->n = o + 1; return o; }
NI static int other(struct s *s) { int o = s->n; s->x = o + 1; return o; }
NI static int itself(int **p) { int *q = *p; *p = q + 1; return *q; }
NI static int volatiles(void) { return vol++ + vol++; }
NI static int globals(void) { return global++ * 2 + global--; }

NI static unsigned twice(const unsigned char *p, int i) { return p[p[i]]; }
NI static unsigned index8(const unsigned char *p, unsigned i) { i = p[i + 1]; return i ? i << 9 : 77; }
NI static int sign8(const unsigned char *p, int i) { unsigned v = p[i]; return (int)v < 0 ? -1 : (int)v; }

/* n is stored in every pass; the loop ends after n was 0. */
NI static unsigned store(struct s *s, unsigned n, unsigned lim) {
  unsigned k = 0, sum = 0;
  s->n = n;
  do {
    if (++k <= lim) sum += k ^ s->n;
  } while (--s->n != 0);
  return sum + k;
}
NI static unsigned post(unsigned n, unsigned *last) {
  unsigned sum = 0;
  do sum += n & 0xff; while (n-- != 0);
  *last = n;
  return sum;
}
NI static unsigned short post16(unsigned short n, unsigned short *last) {
  unsigned short sum = 0;
  do sum += n; while (n-- != 0);
  *last = n;
  return sum;
}
NI static int minus1(const signed char *p, int n) {
  int r = 0;
  while (--n != -1) r = r * 3 + p[n] + n;
  return r;
}

int main(void) {
  struct s s[2] = {{1, 0, buf, {5, 6, 7, 8}, 9}, {0}}, *p = s;
  unsigned last, i, n, want;
  unsigned short last16;
  put(s, 0x1234); put(s, 0xabcd);
  if (s->n != 4 || buf[0] != 0x34 || buf[1] != 0x12 || buf[2] != 0xcd || buf[3] != 0xab) abort();
  if (down(s) != 4 || s->n != 3) abort();
  if (by8(s, 2) != 7 || s->a[2] != 15 || by9(s, 3) != 8 || s->a[3] != -1) abort();
  s->n = -1;
  if (carry(s) != 5 || s->n != 0 || carry(s) != 7 || s->n != 1) abort();
  s->n = 0;
  if (negative(s) != 100 || s->n != -1) abort();
  s->n = 0x10000;
  if (negative(s) != 0x10000 || s->n != 0xffff) abort();
  s->n = 7;
  if (alias(s, &s->n) != 7 + 8 || s->n != 8) abort();
  s->n = 7;
  if (alias(s, &s->x) != 57 || s->n != 8 || s->x != 50) abort();
  if (moved(&p) != 8 || p != s + 1 || s[1].n != 9 || s->n != 8) abort();
  if (other(s) != 8 || s->x != 9 || s->n != 8) abort();
  { int *q = s->a; if (itself(&q) != 5 || q != s->a + 1) abort(); }
  vol = 20; global = 30;
  if (volatiles() != 41 || vol != 22 || globals() != 91 || global != 30) abort();

  for (i = 0; i < 300; i++) buf[i] = i * 7 + 3;
  for (i = 0; i < 299; i++) {
    if (twice(buf, i) != (((i * 7 + 3) & 255) * 7 + 3 & 255)) abort();
    n = (i * 7 + 10) & 255;
    if (index8(buf, i) != (n ? n << 9 : 77) || sign8(buf, i) != (int)((i * 7 + 3) & 255)) abort();
  }

  for (n = 1; n < 70000; n = n < 20 ? n + 1 : n * 5 + 1) {
    unsigned k, c = n, lim = n / 2 + 1;
    for (want = 0, k = 1; c; k++, c--) if (k <= lim) want += k ^ c;
    if (store(s, n, lim) != want + n || s->n != 0) abort();
  }
  if (store(s, 65536, 3) != (1 ^ 65536) + (2 ^ 65535) + (3 ^ 65534) + 65536u) abort();
  if (store(s, 65537, 2) != (1 ^ 65537) + (2 ^ 65536) + 65537u) abort();
  for (i = 0; i < 5; i++) {
    static const unsigned from[5] = {0, 1, 65535, 65536, 65537};
    for (want = 0, n = 0; n <= from[i]; n++) want += n & 0xff;
    if (post(from[i], &last) != want || last != -1u) abort();
  }
  if (post16(0, &last16) != 0 || last16 != 65535 || post16(65535, &last16) != 32768 || last16 != 65535) abort();
  if (minus1((signed char *)"\1\2\3", 3) != ((5 * 3) + 3) * 3 + 1 || minus1(0, 0) != 0) abort();
  return 0;
}
