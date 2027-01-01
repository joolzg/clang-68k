/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Inline assembly as it is common in programs for the Atari ST and the Amiga. */
extern void abort(void);

#define CHECK(got, want)                                                       \
  do {                                                                         \
    if ((unsigned long)(got) != (unsigned long)(want))                         \
      abort();                                                                 \
  } while (0)

/* Several instructions in one line, separated by a semicolon */
static unsigned long swap_words(unsigned long x) {
  unsigned long r;
  __asm__("move.l %1,%0; swap %0" : "=d"(r) : "d"(x));
  return r;
}

static unsigned short swap_bytes(unsigned short x) {
  __asm__("rol.w #8,%0" : "+d"(x) : : "cc");
  return x;
}

/* A loop with a local label */
static void copy_words(short *to, const short *from, short count) {
  count--;
  __asm__ volatile("1:\n\t"
                   "move.w (%1)+,(%0)+\n\t"
                   "dbra %2,1b"
                   : "+a"(to), "+a"(from), "+d"(count)
                   :
                   : "memory", "cc");
}

/* Registers in memory */
static long sum_of_saved(long a, long b) {
  long r;
  __asm__ volatile("movem.l %%d2-%%d3/%%a2,-(%%sp)\n\t"
                   "move.l %1,%%d2\n\t"
                   "move.l %2,%%d3\n\t"
                   "add.l %%d3,%%d2\n\t"
                   "move.l %%d2,%%a2\n\t"
                   "move.l %%a2,%%d0\n\t"
                   "movem.l (%%sp)+,%%d2-%%d3/%%a2\n\t"
                   "move.l %%d0,%0"
                   : "=d"(r)
                   : "r"(a), "r"(b)
                   : "d0", "d2", "d3", "a2", "cc", "memory");
  return r;
}

/* 64-bit arithmetic with the extend flag */
static unsigned long long add64(unsigned long long a, unsigned long long b) {
  unsigned long ah = a >> 32, al = a, bh = b >> 32, bl = b;
  __asm__("add.l %3,%1\n\taddx.l %2,%0"
          : "+d"(ah), "+d"(al)
          : "d"(bh), "d"(bl)
          : "cc");
  return (unsigned long long)ah << 32 | al;
}

static int carry_of_add(unsigned char a, unsigned char b) {
  unsigned char c;
  __asm__("add.b %2,%1\n\tscs %0\n\tneg.b %0"
          : "=d"(c), "+d"(a)
          : "d"(b)
          : "cc");
  return c;
}

/* Memory operands; the name of a static variable ends like a size */
static unsigned char set_bits(void) {
  static unsigned char w = 0x10;
  static unsigned short l = 1;
  __asm__("bset #0,%0" : "+m"(w));
  __asm__("tas %0" : "+m"(w));
  __asm__("addq.w #7,%0" : "+m"(l) : : "cc");
  __asm__("lsl.w %0" : "+m"(l) : : "cc");
  return w + l;
}

/* Immediate operands */
static int constants(void) {
  int r;
  __asm__("moveq %1,%0\n\tadd.w %2,%0\n\tsubq.l %3,%0"
          : "=d"(r)
          : "i"(100), "i"(1000), "i"(8)
          : "cc");
  return r;
}

/* Packed decimal numbers */
static unsigned char add_bcd(unsigned char a, unsigned char b) {
  __asm__("move.w #0,%%ccr\n\tabcd %1,%0" : "+d"(a) : "d"(b) : "cc");
  return a;
}

/* The hardware needs every second byte. */
static void put_every_second(unsigned char *at, long value) {
  __asm__ volatile("movep.l %1,1(%0)" : : "a"(at), "d"(value) : "memory");
}

static long divide(long value, short by, short *rest) {
  __asm__("divs.w %1,%0" : "+d"(value) : "dm"(by) : "cc");
  *rest = value >> 16;
  return (short)value;
}

/* A data definition in the code, jumped over */
static int data_in_code(void) {
  int r;
  __asm__("bra.s 2f\n1:\tdc.w 0xa00a,1234\n\t.even\n2:\tlea 1b(%%pc),%%a0\n\t"
          "moveq #0,%0\n\tmove.w 2(%%a0),%0"
          : "=d"(r)
          :
          : "a0", "cc");
  return r;
}

/* A subroutine in assembly with the arguments on the stack */
long scale(long, long);
__asm__(".text\n\t.even\n\t.globl scale\n"
        "scale:\n\tlink %fp,#-4\n\tmove.l 8(%fp),%d0\n\tmove.l 12(%fp),%d1\n\t"
        "move.l %d1,-4(%fp)\n\tlsl.l #2,%d0\n\tadd.l -4(%fp),%d0\n\t"
        "exg %d0,%d1\n\texg %d1,%d0\n\tunlk %fp\n\trts");

int main(void) {
  static const short from[4] = {1, -2, 3, -4};
  short to[4] = {0}, rest;
  unsigned char port[9] = {0};
  long q;

  CHECK(swap_words(0x12345678), 0x56781234);
  CHECK(swap_bytes(0x1234), 0x3412);
  copy_words(to, from, 4);
  CHECK(to[0] == 1 && to[1] == -2 && to[2] == 3 && to[3] == -4, 1);
  CHECK(sum_of_saved(40, 2), 42);
  CHECK(add64(0x1ffffffffULL, 1) >> 32, 2);
  CHECK(carry_of_add(200, 100), 1);
  CHECK(carry_of_add(100, 100), 0);
  CHECK(set_bits(), 0x91 + 16);
  CHECK(constants(), 1092);
  CHECK(add_bcd(0x19, 0x28), 0x47);
  put_every_second(port, 0x01020304);
  CHECK(port[1] == 1 && port[3] == 2 && port[5] == 3 && port[7] == 4 &&
                     port[2] == 0, 1);
  q = divide(-100007, 10, &rest);
  CHECK(q, -10000);
  CHECK(rest, -7);
  CHECK(data_in_code(), 1234);
  CHECK(scale(10, 2), 42);

  return 0;
}
