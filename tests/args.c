/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Arguments without a size and with a high alignment */
#include <stdarg.h>
extern void abort(void);
struct E{}; struct A{long a,b;} __attribute__((aligned(16))); struct B{long a[8];} __attribute__((aligned(32)));
__attribute__((noinline)) long f(int n,struct E e,long a,struct A x,char c,struct B y,long b){ if(((long)&x&15)||((long)&y&31))abort(); return n+a*2+x.a*3+x.b*5+c*7+y.a[0]*11+y.a[7]*13+b*17; }
__attribute__((noinline)) long g(int n,...){ va_list ap; struct E e; struct A x; struct B y; long r; va_start(ap,n); e=va_arg(ap,struct E); r=va_arg(ap,long)*2; x=va_arg(ap,struct A); r+=va_arg(ap,int)*7; y=va_arg(ap,struct B); r+=va_arg(ap,long)*17; e=va_arg(ap,struct E); r+=va_arg(ap,long); va_end(ap); return r+x.a*3+x.b*5+y.a[0]*11+y.a[7]*13; }
int main(void){ struct E e; struct A x={3,4}; struct B y={{5,0,0,0,0,0,0,6}};
 long w=1*2+9+20+2*7+55+78+8*17; if(f(1,e,1,x,2,y,8)!=1+w)abort(); if(g(1,e,1L,x,2,y,8L,e,100L)!=w+100)abort(); return 0; }
