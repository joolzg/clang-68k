// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Freestanding-style C++: templates, virtual dispatch, constexpr.
extern "C" int printf(const char *, ...);
struct Shape { virtual int area() const = 0; };
struct Sq : Shape { int s; constexpr Sq(int s) : s(s) {} int area() const override { return s * s; } };
struct Rect : Shape { int w, h; constexpr Rect(int w, int h) : w(w), h(h) {} int area() const override { return w * h; } };
template <class T> __attribute__((noinline)) T biggest(T a, T b) { return a > b ? a : b; }
__attribute__((noinline)) int total(const Shape *const *p, int n) { int t = 0; while (n--) t += (*p++)->area(); return t; }
int main() {
  Sq a(7); Rect b(3, 5);
  const Shape *l[] = {&a, &b};
  printf("total %d\n", total(l, 2));
  printf("max %d %d\n", biggest(3, 9), (int)biggest<short>(-3, -9));
}
