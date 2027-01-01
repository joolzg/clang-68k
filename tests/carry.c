/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Comparisons as masks and as carries: CMP does not set X, which SUBX and ADDX read */
extern void abort(void);
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8; typedef unsigned long long u64;
#define T(t) \
 __attribute__((noinline)) t m1_##t(t a,t b){return a<b?-1:0;} \
 __attribute__((noinline)) t m2_##t(t a,t b){return a<b?0:-1;} \
 __attribute__((noinline)) t m3_##t(t a,t b){return a>=b?-1:0;} \
 __attribute__((noinline)) t m4_##t(t a,t b){return a==0?-1:b;} \
 __attribute__((noinline)) t m5_##t(t a,t b){return a==0?b:-1;} \
 __attribute__((noinline)) t m6_##t(t a,t b){return a!=0?-1:0;} \
 __attribute__((noinline)) t c1_##t(t a,t b,t c){return c+(a<b);} \
 __attribute__((noinline)) t c2_##t(t a,t b,t c){return c-(a<b);} \
 __attribute__((noinline)) t c3_##t(t a,t b,t c,t d){return c+d+(a<b);} \
 __attribute__((noinline)) t c4_##t(t a,t b,t c,t d){return c-d-(b>a);} \
 static void t_##t(t a,t b){ int l=a<b; t c=a^0x5a,d=b+3; \
  if(m1_##t(a,b)!=(t)-l||m2_##t(a,b)!=(t)(l-1)||m3_##t(a,b)!=(t)(l-1))abort(); \
  if(m4_##t(a,b)!=(t)(a?b:-1)||m5_##t(a,b)!=(t)(a?-1:b)||m6_##t(a,b)!=(t)(a?-1:0))abort(); \
  if(c1_##t(a,b,c)!=(t)(c+l)||c2_##t(a,b,c)!=(t)(c-l)||c3_##t(a,b,c,d)!=(t)(c+d+l)||c4_##t(a,b,c,d)!=(t)(c-d-l))abort(); }
T(u8) T(u16) T(u32) T(u64)
static const u64 v[]={0,1,2,3,127,128,255,256,32767,32768,65535,65536,0x7fffffff,0x80000000u,0xffffffffu,0x100000000ull,0x1ffffffffull,0x8000000000000000ull,-1ull};
/* 96-bit addition with explicit carries */
__attribute__((noinline)) void add96(u32*r,const u32*a,const u32*b){u32 c=0;int i;for(i=0;i<3;i++){u32 s=a[i]+b[i];u32 c1=s<a[i];u32 t=s+c;c=c1|(t<s);r[i]=t;}}
int main(void){unsigned i,j,n=sizeof v/sizeof*v; u32 a[3]={-1u,-1u,1},b[3]={1,0,5},r[3];
 for(i=0;i<n;i++)for(j=0;j<n;j++){__asm__ volatile("add.w #0x7fff,%%d0":::"d0","cc");t_u8(v[i],v[j]);__asm__ volatile("move.l #-1,%%d0\n add.l %%d0,%%d0":::"d0","cc");t_u16(v[i],v[j]);t_u32(v[i],v[j]);t_u64(v[i],v[j]);}
 add96(r,a,b); if(r[0]||r[1]||r[2]!=7)abort(); return 0;}
