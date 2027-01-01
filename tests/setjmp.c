/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* __builtin_setjmp and __builtin_longjmp */
extern void abort(void);
#define NOINLINE __attribute__((noinline))

static void *buf[5], *outer[5];
static volatile int count;

NOINLINE void jump(void **b) { __builtin_longjmp(b, 1); }

/* Change all registers and the stack before the jump. */
NOINLINE void trash(void **b, int depth) {
  volatile char used[100];
  int i;
  for (i = 0; i < 100; i++)
    used[i] = i + depth;
  if (depth)
    trash(b, depth - 1);
  else {
    __asm__ volatile("" : : : "d2", "d3", "d4", "d5", "d6", "d7", "a2", "a3",
                     "a4");
    __asm__ volatile("moveq #-1,%%d2\n\tmove.l %%d2,%%d3\n\tmove.l %%d2,%%d4\n\t"
                     "move.l %%d2,%%d5\n\tmove.l %%d2,%%d6\n\tmove.l %%d2,%%d7\n\t"
                     "move.l %%d2,%%a2\n\tmove.l %%d2,%%a3\n\tmove.l %%d2,%%a4"
                     : : : "d2", "d3", "d4", "d5", "d6", "d7", "a2", "a3", "a4",
                     "cc");
    count++;
    jump(b);
  }
  if (used[1] != 1 + depth)
    abort();
}

/* Values that are only needed after the jump; the other path needs many
   others at the same time. */
NOINLINE int values(int a, int b, int c, int d) {
  int t = a * 3, u = b ^ 0x5555, v = c + d, w = c - d, x = a + b, y = b * d;
  if (__builtin_setjmp(buf) == 0) {
    int e = a + 1, f = b + 2, g = c + 3, h = d + 4, i = a ^ b, j = c ^ d;
    trash(outer, 0);
    trash(buf, (e ^ f ^ g ^ h ^ i ^ j) & 3);
    return -1;
  }
  return t + u + v + w + x + y;
}

/* The last call of a function must not remove its frame. */
NOINLINE int last_call(int a) {
  int r = a * 7;
  if (__builtin_setjmp(buf))
    return r;
  trash(buf, 3);
  return 0;
}
NOINLINE int leave(int a) { trash(buf, a); return 5; }
NOINLINE int tail(int a) {
  int r = a * 9;
  if (!__builtin_setjmp(buf))
    return leave(a);
  return r;
}

/* Jump back several times. */
NOINLINE int loop(int n) {
  volatile int i = 0;
  int sum = n;
  __builtin_setjmp(buf);
  i++;
  if (i < n)
    trash(buf, i & 1);
  return i + sum;
}

/* An array of variable size, and one with an alignment above the usual one */
NOINLINE void fill(char *p, int n) { while (n--) *p++ = n; }
NOINLINE int dynamic(int n, int a) {
  char aligned[20] __attribute__((aligned(64)));
  char array[n];
  int r = a * 5;
  fill(aligned, 20);
  fill(array, n);
  if (__builtin_setjmp(buf) == 0)
    trash(buf, 2);
  if (((unsigned long)aligned & 63) || aligned[0] != 19 || array[0] != n - 1 ||
      array[n - 1] != 0)
    abort();
  fill(aligned, 20);
  return r + aligned[1] + a;
}
NOINLINE int variable(int n, int a) {
  char array[n];
  fill(array, n);
  if (__builtin_setjmp(buf) == 0)
    trash(buf, 1);
  return array[0] + a;
}

/* The buffer is a variable of this function. */
NOINLINE int local(int a) {
  void *b[5];
  if (__builtin_setjmp(b) == 0)
    trash(b, 2);
  return a + 1;
}

/* A frame above 32 KB */
NOINLINE int large(int a) {
  volatile char big[40000];
  big[0] = a;
  big[39999] = a + 1;
  if (__builtin_setjmp(buf) == 0)
    trash(buf, 2);
  return big[0] + big[39999];
}

NOINLINE double real(double a) {
  double r = a * 2.5;
  if (__builtin_setjmp(buf) == 0)
    trash(buf, 2);
  return r;
}

NOINLINE long long wide(long long a) {
  if (__builtin_setjmp(buf) == 0)
    trash(buf, 2);
  return a + 1;
}

int main(void) {
  int before = 0x1234;
  if (__builtin_setjmp(outer) == 0)
    values(1, 2, 3, 4);
  if (count != 1)
    abort();
  if (last_call(6) != 42 || tail(5) != 45)
    abort();
  if (loop(5) != 10)
    abort();
  if (dynamic(50, 7) != 60 || variable(33, 9) != 41)
    abort();
  if (local(1) != 2 || large(10) != 21 || real(4.0) != 10.0)
    abort();
  if (wide(0x1ffffffffLL) != 0x200000000LL || before != 0x1234)
    abort();
  return 0;
}
