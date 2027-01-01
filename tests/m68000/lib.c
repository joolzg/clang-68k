/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* The few C library functions the tests need. */
typedef __SIZE_TYPE__ size_t;
#ifdef __mcoldfire__ /* see ../coldfire/start.S */
void exit(int);
int putchar(int);
#else
void exit(int c) { *(volatile long *)0xf00000 = c; for (;;); }
int putchar(int c) { *(volatile char *)0xf00004 = c; return c; }
#endif
void abort(void) { exit(77); }
int puts(const char *s) { while (*s) putchar(*s++); putchar('\n'); return 0; }
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) a++, b++; return (unsigned char)*a - (unsigned char)*b; }
int strncmp(const char *a, const char *b, size_t n) { while (n && *a && *a == *b) a++, b++, n--; return n ? (unsigned char)*a - (unsigned char)*b : 0; }
char *strcpy(char *d, const char *s) { char *p = d; while ((*p++ = *s++)); return d; }
char *strcat(char *d, const char *s) { strcpy(d + strlen(d), s); return d; }
char *strchr(const char *s, int c) { for (;; s++) { if (*s == (char)c) return (char *)s; if (!*s) return 0; } }
static char heap[65536] __attribute__((aligned(8)));
static size_t used;
void *malloc(size_t n) { void *p = heap + used; used += (n + 7) & ~7; return used <= sizeof heap ? p : 0; }
void *calloc(size_t a, size_t b) { return malloc(a * b); }
void free(void *p) { (void)p; }
