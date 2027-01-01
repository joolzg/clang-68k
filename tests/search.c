/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Loops with two exits, whose pointers are used afterwards, and copies from memory to memory. */
extern void abort(void);
#define NOINLINE __attribute__((noinline))
#define CHECK(x) do { if (!(x)) abort(); } while (0)

#define FUNCTIONS(NAME, TYPE)                                                           \
  NOINLINE const TYPE *NAME##find(const TYPE *p, TYPE c, unsigned long n) {             \
    for (; n--; p++) if (*p == c) return p;                                             \
    return 0;                                                                           \
  }                                                                                     \
  NOINLINE const TYPE *NAME##end(const TYPE *p, const TYPE *e, TYPE c) {                \
    while (p != e && *p != c) p++;                                                      \
    return p;                                                                           \
  }                                                                                     \
  NOINLINE long NAME##cmp(const TYPE *a, const TYPE *b, unsigned long n) {              \
    for (; n--; a++, b++) if (*a != *b) return (long) *a - (long) *b;                   \
    return 0;                                                                           \
  }                                                                                     \
  NOINLINE long NAME##same(const TYPE *a, const TYPE *b) {                              \
    const TYPE *s = a;                                                                  \
    while (*a && *a == *b) a++, b++;                                                    \
    return (a - s) * 2 + (*a == *b);                                                    \
  }                                                                                     \
  NOINLINE long NAME##sum(const TYPE *p, const TYPE **last) {                           \
    long sum = 0;                                                                       \
    while (*p != 9) { sum += *p; if (sum > 20) break; p++; }                            \
    *last = p;                                                                          \
    return sum;                                                                         \
  }                                                                                     \
  NOINLINE TYPE *NAME##copy(TYPE *to, const TYPE *from) {                               \
    while ((*to++ = *from++)) ;                                                         \
    return to;                                                                          \
  }                                                                                     \
  NOINLINE int NAME##table(TYPE *to, const TYPE *map, const unsigned char *i) {         \
    to[0] = map[i[0]]; to[9] = map[i[1]]; to[18] = map[i[2]]; to[27] = map[i[3]];       \
    to[36] = map[i[0]]; to[45] = map[i[1]]; to[54] = map[i[2]]; to[63] = map[i[3]];     \
    return (to[7] = map[3]) == 0;                                                       \
  }                                                                                     \
  NOINLINE void NAME##test(void) {                                                      \
    static const TYPE x[] = {1, 2, 3, 4, 5, 9, 7, 0, 8}, y[] = {1, 2, 3, 4, 6, 9, 7, 0}; \
    static const unsigned char index[] = {2, 0, 6, 4};                                  \
    static TYPE to[64];                                                                 \
    const TYPE *last;                                                                   \
    int i;                                                                              \
    CHECK(NAME##find(x, 1, 9) == x && NAME##find(x, 4, 9) == x + 3);                    \
    CHECK(NAME##find(x, 8, 9) == x + 8 && !NAME##find(x, 8, 8) && !NAME##find(x, 1, 0)); \
    CHECK(NAME##end(x, x + 9, 1) == x && NAME##end(x, x + 9, 9) == x + 5);              \
    CHECK(NAME##end(x, x + 4, 9) == x + 4 && NAME##end(x, x, 1) == x);                  \
    CHECK(NAME##cmp(x, y, 4) == 0 && NAME##cmp(x, y, 5) == -1 && NAME##cmp(y, x, 8) == 1); \
    CHECK(NAME##cmp(x, y, 0) == 0 && NAME##cmp(x, x + 1, 1) == -1);                     \
    CHECK(NAME##same(x, x) == 15 && NAME##same(x, y) == 8 && NAME##same(x + 7, y) == 0); \
    CHECK(NAME##same(x + 5, y + 5) == 5 && NAME##same(x + 7, y + 7) == 1);              \
    CHECK(NAME##sum(x, &last) == 15 && last == x + 5);                                  \
    CHECK(NAME##copy(to, x) == to + 8 && NAME##cmp(to, x, 8) == 0 && to[8] == 0);       \
    CHECK(NAME##copy(to, x + 7) == to + 1 && to[0] == 0 && to[1] == 2);                 \
    CHECK(!NAME##table(to, x, index) && to[7] == 4);                                    \
    for (i = 0; i < 8; i++) CHECK(to[i * 9] == x[index[i & 3]]);                        \
  }
FUNCTIONS(ub, unsigned char)
FUNCTIONS(sb, signed char)
FUNCTIONS(s, short)
FUNCTIONS(l, long)

/* The address uses the register that is loaded */
struct list { struct list *next; long value; };
NOINLINE void self(struct list **p) { struct list *q = *p; q->next = q; }
NOINLINE long follow(struct list *p, struct list **to) {
  long n = 0;
  while (p->next) { *to++ = p->next; p = p->next; n += p->value; }
  return n;
}

int main(void) {
  struct list c = {0, 5}, b = {&c, 7}, a = {&b, 9}, *to[2], *p = &a;
  ubtest(); sbtest(); stest(); ltest();
  CHECK(follow(&a, to) == 12 && to[0] == &b && to[1] == &c);
  self(&p);
  CHECK(a.next == &a);
  return 0;
}
