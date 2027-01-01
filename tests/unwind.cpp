// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// C++ exceptions: they need the unwind information of every kind of frame, and
// the registers that the functions saved.
extern "C" void abort();
#define NOINLINE __attribute__((noinline))

static volatile int zero;
static int destroyed;
static void check(bool ok) {
  if (!ok)
    abort();
}

struct Guard {
  int id;
  explicit Guard(int i) : id(i) {}
  ~Guard() { destroyed += id; }
};
struct Big {
  int a, b, c;
  long long d;
};

NOINLINE void use(void *p) { __asm__ volatile("" : : "a"(p) : "memory"); }
NOINLINE int id(int x) {
  __asm__ volatile("" : "+d"(x));
  return x;
}

NOINLINE void raise(int kind) {
  if (kind == 1)
    throw 42;
  if (kind == 2)
    throw Big{1, 2, 3, 0x123456789LL};
  if (kind == 3)
    throw "text";
}

// The registers have to survive in the callers.
NOINLINE int one(int kind) {
  int a = id(5);
  raise(kind);
  return id(a) + a;
}
NOINLINE int two(int kind) {
  int a = id(5), b = id(6);
  raise(id(kind));
  return id(a) * b + a;
}
NOINLINE int many(int kind) {
  int a = id(1), b = id(2), c = id(3), d = id(4), e = id(5), f = id(6);
  int *p = new int(id(7)), *q = new int(id(8)), *r = new int(id(9));
  raise(kind);
  int s = a + b * c + d * e + f + *p + *q * *r;
  delete p;
  delete q;
  delete r;
  return s;
}
NOINLINE int frame(int kind) {
  int buf[300], a = id(3);
  use(buf);
  raise(kind);
  use(buf);
  return a + id(a);
}
NOINLINE int bigframe(int kind) {
  int buf[12000], a = id(3);
  use(buf);
  raise(kind);
  use(buf);
  return a + id(a);
}
NOINLINE int variable(int kind) {
  int a = id(3), b = id(9);
  int *buf = (int *)__builtin_alloca(id(40));
  use(buf);
  raise(kind);
  use(buf);
  return a + id(b);
}
NOINLINE int aligned(int kind) {
  __attribute__((aligned(64))) int buf[4];
  int a = id(3), b = id(9), c = id(1);
  use(buf);
  check(((unsigned long)buf & 63) == 0);
  raise(kind);
  use(buf);
  return a + id(b) * c;
}
NOINLINE int alignedvariable(int kind) {
  __attribute__((aligned(64))) int buf[4];
  int a = id(3), b = id(9), c = id(1);
  int *more = (int *)__builtin_alloca(id(40));
  use(buf);
  use(more);
  raise(kind);
  use(more);
  return a + id(b) * c;
}
NOINLINE int cleanup(int kind) {
  Guard g(id(100));
  int a = id(3), b = many(kind);
  Guard h(id(1000));
  raise(kind);
  return a + b;
}
NOINLINE int rethrow(int kind) {
  int a = id(77);
  try {
    return cleanup(kind) + a;
  } catch (int &x) {
    x += a;
    throw;
  }
}

typedef int (*Function)(int);
NOINLINE int outer(Function f, int kind) {
  // more values than registers
  int v[12];
  for (int i = 0; i < 12; i++)
    v[i] = id(i * i + kind);
  int a = v[0], b = v[1], c = v[2], d = v[3], e = v[4], g = v[5], h = v[6],
      i = v[7], j = v[8], k = v[9], l = v[10], m = v[11];
  int result = 0;
  for (int round = 0; round < 3; round++) {
    try {
      f(kind);
      result += 1;
    } catch (int x) {
      result += x;
    } catch (const Big &x) {
      check(x.a == 1 && x.b == 2 && x.c == 3 && x.d == 0x123456789LL);
      result += 1000;
    } catch (const char *x) {
      check(x[0] == 't' && x[3] == 't');
      result += 2000;
    }
    check(a == kind && b == 1 + kind && c == 4 + kind && d == 9 + kind &&
          e == 16 + kind && g == 25 + kind && h == 36 + kind);
    check(i == 49 + kind && j == 64 + kind && k == 81 + kind &&
          l == 100 + kind && m == 121 + kind);
  }
  return result;
}

int main() {
  const Function all[] = {one,      two,     many,    frame,
                          bigframe, variable, aligned, alignedvariable,
                          cleanup};
  for (Function f : all) {
    check(outer(f, 0) == 3);
    check(outer(f, 1) == 3 * 42);
    check(outer(f, 2) == 3000);
    check(outer(f, 3) == 6000);
  }
  check(destroyed == 12 * 100 + 3 * 1000);
  check(outer(rethrow, 1) == 3 * (42 + 77));
  check(outer(rethrow, 3) == 6000);
  return 0;
}
