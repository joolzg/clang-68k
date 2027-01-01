/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* The functions that compiled code may call even without a C library. */
typedef __SIZE_TYPE__ size_t;
typedef unsigned long __attribute__((may_alias)) word;
#define ODD(p) ((size_t)(p) & 1)

void *memcpy(void *restrict d, const void *restrict s, size_t n) {
  char *p = d;
  const char *q = s;
  if (n >= 8 && ODD(p) == ODD(q)) {
    if (ODD(p))
      *p++ = *q++, n--;
    for (; n >= 4; n -= 4, p += 4, q += 4)
      *(word *)p = *(const word *)q;
  }
  while (n--)
    *p++ = *q++;
  return d;
}

void *memmove(void *d, const void *s, size_t n) {
  char *p = d;
  const char *q = s;
  if (p <= q || p >= q + n)
    return n ? memcpy(d, s, n) : d; /* memcpy above copies upwards */
  while (n--)
    p[n] = q[n];
  return d;
}

void *memset(void *d, int c, size_t n) {
  char *p = d;
  if (n >= 8) {
    unsigned long v = (unsigned char)c;
    v |= v << 8;
    v |= v << 16;
    if (ODD(p))
      *p++ = c, n--;
    for (; n >= 4; n -= 4, p += 4)
      *(word *)p = v;
  }
  while (n--)
    *p++ = c;
  return d;
}

int memcmp(const void *a, const void *b, size_t n) {
  const unsigned char *p = a, *q = b;
  for (; n--; p++, q++)
    if (*p != *q)
      return *p - *q;
  return 0;
}

int bcmp(const void *a, const void *b, size_t n) { return memcmp(a, b, n); }
