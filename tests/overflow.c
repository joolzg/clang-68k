/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* All overflow builtins as a value, a branch and a select, compared with 64-bit
   arithmetic. Calls abort() for a wrong result. */
typedef long long ll;
extern void abort(void);
int bad;
static const ll v[]={0,1,2,5,15,16,17,127,128,129,181,182,254,255,256,257,300,0x7fff,0x8000,0x8001,0xb504,0xb505,0xffff,0x10000,0x12345,0x7fffffffLL,0x80000000LL,0x80000001LL,0xfffffffeLL,0xffffffffLL,-1,-2,-16,-17,-127,-128,-129,-182,-32767,-32768,-32769,-46340,-46341,-65536,-2147483647LL,-2147483648LL};
#define N (sizeof v/sizeof *v)
__attribute__((noinline)) int v_add_u8(unsigned char a,unsigned char b,unsigned char*r){return __builtin_add_overflow(a,b,r);}
__attribute__((noinline)) int b_add_u8(unsigned char a,unsigned char b,unsigned char*r){if(__builtin_add_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_add_u8(unsigned char a,unsigned char b,int x,int y){unsigned char r; return __builtin_add_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) unsigned char z_add_u8(unsigned char a,unsigned char b){unsigned char r; return __builtin_add_overflow(a,b,&r)?(unsigned char)-1:r;}
static void t_add_u8(ll x,ll y){unsigned char a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)+b; int o=e<(0LL)||e>(255LL);
 if(v_add_u8(a,b,&r)!=o||r!=(unsigned char)e)abort(); if(b_add_u8(a,b,&q)!=(o?9:7)||q!=(unsigned char)e)abort(); if(s_add_u8(a,b,11,22)!=(o?11:22))abort(); if(z_add_u8(a,b)!=(o?(unsigned char)-1:(unsigned char)e))abort();}
__attribute__((noinline)) int v_sub_u8(unsigned char a,unsigned char b,unsigned char*r){return __builtin_sub_overflow(a,b,r);}
__attribute__((noinline)) int b_sub_u8(unsigned char a,unsigned char b,unsigned char*r){if(__builtin_sub_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_sub_u8(unsigned char a,unsigned char b,int x,int y){unsigned char r; return __builtin_sub_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) unsigned char z_sub_u8(unsigned char a,unsigned char b){unsigned char r; return __builtin_sub_overflow(a,b,&r)?(unsigned char)-1:r;}
static void t_sub_u8(ll x,ll y){unsigned char a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)-b; int o=e<(0LL)||e>(255LL);
 if(v_sub_u8(a,b,&r)!=o||r!=(unsigned char)e)abort(); if(b_sub_u8(a,b,&q)!=(o?9:7)||q!=(unsigned char)e)abort(); if(s_sub_u8(a,b,11,22)!=(o?11:22))abort(); if(z_sub_u8(a,b)!=(o?(unsigned char)-1:(unsigned char)e))abort();}
__attribute__((noinline)) int v_mul_u8(unsigned char a,unsigned char b,unsigned char*r){return __builtin_mul_overflow(a,b,r);}
__attribute__((noinline)) int b_mul_u8(unsigned char a,unsigned char b,unsigned char*r){if(__builtin_mul_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_mul_u8(unsigned char a,unsigned char b,int x,int y){unsigned char r; return __builtin_mul_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) unsigned char z_mul_u8(unsigned char a,unsigned char b){unsigned char r; return __builtin_mul_overflow(a,b,&r)?(unsigned char)-1:r;}
static void t_mul_u8(ll x,ll y){unsigned char a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)*b; int o=e<(0LL)||e>(255LL);
 if(v_mul_u8(a,b,&r)!=o||r!=(unsigned char)e)abort(); if(b_mul_u8(a,b,&q)!=(o?9:7)||q!=(unsigned char)e)abort(); if(s_mul_u8(a,b,11,22)!=(o?11:22))abort(); if(z_mul_u8(a,b)!=(o?(unsigned char)-1:(unsigned char)e))abort();}
__attribute__((noinline)) int v_add_s8(signed char a,signed char b,signed char*r){return __builtin_add_overflow(a,b,r);}
__attribute__((noinline)) int b_add_s8(signed char a,signed char b,signed char*r){if(__builtin_add_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_add_s8(signed char a,signed char b,int x,int y){signed char r; return __builtin_add_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) signed char z_add_s8(signed char a,signed char b){signed char r; return __builtin_add_overflow(a,b,&r)?(signed char)-1:r;}
static void t_add_s8(ll x,ll y){signed char a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)+b; int o=e<(-128LL)||e>(127LL);
 if(v_add_s8(a,b,&r)!=o||r!=(signed char)e)abort(); if(b_add_s8(a,b,&q)!=(o?9:7)||q!=(signed char)e)abort(); if(s_add_s8(a,b,11,22)!=(o?11:22))abort(); if(z_add_s8(a,b)!=(o?(signed char)-1:(signed char)e))abort();}
__attribute__((noinline)) int v_sub_s8(signed char a,signed char b,signed char*r){return __builtin_sub_overflow(a,b,r);}
__attribute__((noinline)) int b_sub_s8(signed char a,signed char b,signed char*r){if(__builtin_sub_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_sub_s8(signed char a,signed char b,int x,int y){signed char r; return __builtin_sub_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) signed char z_sub_s8(signed char a,signed char b){signed char r; return __builtin_sub_overflow(a,b,&r)?(signed char)-1:r;}
static void t_sub_s8(ll x,ll y){signed char a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)-b; int o=e<(-128LL)||e>(127LL);
 if(v_sub_s8(a,b,&r)!=o||r!=(signed char)e)abort(); if(b_sub_s8(a,b,&q)!=(o?9:7)||q!=(signed char)e)abort(); if(s_sub_s8(a,b,11,22)!=(o?11:22))abort(); if(z_sub_s8(a,b)!=(o?(signed char)-1:(signed char)e))abort();}
__attribute__((noinline)) int v_mul_s8(signed char a,signed char b,signed char*r){return __builtin_mul_overflow(a,b,r);}
__attribute__((noinline)) int b_mul_s8(signed char a,signed char b,signed char*r){if(__builtin_mul_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_mul_s8(signed char a,signed char b,int x,int y){signed char r; return __builtin_mul_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) signed char z_mul_s8(signed char a,signed char b){signed char r; return __builtin_mul_overflow(a,b,&r)?(signed char)-1:r;}
static void t_mul_s8(ll x,ll y){signed char a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)*b; int o=e<(-128LL)||e>(127LL);
 if(v_mul_s8(a,b,&r)!=o||r!=(signed char)e)abort(); if(b_mul_s8(a,b,&q)!=(o?9:7)||q!=(signed char)e)abort(); if(s_mul_s8(a,b,11,22)!=(o?11:22))abort(); if(z_mul_s8(a,b)!=(o?(signed char)-1:(signed char)e))abort();}
__attribute__((noinline)) int v_add_u16(unsigned short a,unsigned short b,unsigned short*r){return __builtin_add_overflow(a,b,r);}
__attribute__((noinline)) int b_add_u16(unsigned short a,unsigned short b,unsigned short*r){if(__builtin_add_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_add_u16(unsigned short a,unsigned short b,int x,int y){unsigned short r; return __builtin_add_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) unsigned short z_add_u16(unsigned short a,unsigned short b){unsigned short r; return __builtin_add_overflow(a,b,&r)?(unsigned short)-1:r;}
static void t_add_u16(ll x,ll y){unsigned short a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)+b; int o=e<(0LL)||e>(65535LL);
 if(v_add_u16(a,b,&r)!=o||r!=(unsigned short)e)abort(); if(b_add_u16(a,b,&q)!=(o?9:7)||q!=(unsigned short)e)abort(); if(s_add_u16(a,b,11,22)!=(o?11:22))abort(); if(z_add_u16(a,b)!=(o?(unsigned short)-1:(unsigned short)e))abort();}
__attribute__((noinline)) int v_sub_u16(unsigned short a,unsigned short b,unsigned short*r){return __builtin_sub_overflow(a,b,r);}
__attribute__((noinline)) int b_sub_u16(unsigned short a,unsigned short b,unsigned short*r){if(__builtin_sub_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_sub_u16(unsigned short a,unsigned short b,int x,int y){unsigned short r; return __builtin_sub_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) unsigned short z_sub_u16(unsigned short a,unsigned short b){unsigned short r; return __builtin_sub_overflow(a,b,&r)?(unsigned short)-1:r;}
static void t_sub_u16(ll x,ll y){unsigned short a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)-b; int o=e<(0LL)||e>(65535LL);
 if(v_sub_u16(a,b,&r)!=o||r!=(unsigned short)e)abort(); if(b_sub_u16(a,b,&q)!=(o?9:7)||q!=(unsigned short)e)abort(); if(s_sub_u16(a,b,11,22)!=(o?11:22))abort(); if(z_sub_u16(a,b)!=(o?(unsigned short)-1:(unsigned short)e))abort();}
__attribute__((noinline)) int v_mul_u16(unsigned short a,unsigned short b,unsigned short*r){return __builtin_mul_overflow(a,b,r);}
__attribute__((noinline)) int b_mul_u16(unsigned short a,unsigned short b,unsigned short*r){if(__builtin_mul_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_mul_u16(unsigned short a,unsigned short b,int x,int y){unsigned short r; return __builtin_mul_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) unsigned short z_mul_u16(unsigned short a,unsigned short b){unsigned short r; return __builtin_mul_overflow(a,b,&r)?(unsigned short)-1:r;}
static void t_mul_u16(ll x,ll y){unsigned short a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)*b; int o=e<(0LL)||e>(65535LL);
 if(v_mul_u16(a,b,&r)!=o||r!=(unsigned short)e)abort(); if(b_mul_u16(a,b,&q)!=(o?9:7)||q!=(unsigned short)e)abort(); if(s_mul_u16(a,b,11,22)!=(o?11:22))abort(); if(z_mul_u16(a,b)!=(o?(unsigned short)-1:(unsigned short)e))abort();}
__attribute__((noinline)) int v_add_s16(short a,short b,short*r){return __builtin_add_overflow(a,b,r);}
__attribute__((noinline)) int b_add_s16(short a,short b,short*r){if(__builtin_add_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_add_s16(short a,short b,int x,int y){short r; return __builtin_add_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) short z_add_s16(short a,short b){short r; return __builtin_add_overflow(a,b,&r)?(short)-1:r;}
static void t_add_s16(ll x,ll y){short a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)+b; int o=e<(-32768LL)||e>(32767LL);
 if(v_add_s16(a,b,&r)!=o||r!=(short)e)abort(); if(b_add_s16(a,b,&q)!=(o?9:7)||q!=(short)e)abort(); if(s_add_s16(a,b,11,22)!=(o?11:22))abort(); if(z_add_s16(a,b)!=(o?(short)-1:(short)e))abort();}
__attribute__((noinline)) int v_sub_s16(short a,short b,short*r){return __builtin_sub_overflow(a,b,r);}
__attribute__((noinline)) int b_sub_s16(short a,short b,short*r){if(__builtin_sub_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_sub_s16(short a,short b,int x,int y){short r; return __builtin_sub_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) short z_sub_s16(short a,short b){short r; return __builtin_sub_overflow(a,b,&r)?(short)-1:r;}
static void t_sub_s16(ll x,ll y){short a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)-b; int o=e<(-32768LL)||e>(32767LL);
 if(v_sub_s16(a,b,&r)!=o||r!=(short)e)abort(); if(b_sub_s16(a,b,&q)!=(o?9:7)||q!=(short)e)abort(); if(s_sub_s16(a,b,11,22)!=(o?11:22))abort(); if(z_sub_s16(a,b)!=(o?(short)-1:(short)e))abort();}
__attribute__((noinline)) int v_mul_s16(short a,short b,short*r){return __builtin_mul_overflow(a,b,r);}
__attribute__((noinline)) int b_mul_s16(short a,short b,short*r){if(__builtin_mul_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_mul_s16(short a,short b,int x,int y){short r; return __builtin_mul_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) short z_mul_s16(short a,short b){short r; return __builtin_mul_overflow(a,b,&r)?(short)-1:r;}
static void t_mul_s16(ll x,ll y){short a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)*b; int o=e<(-32768LL)||e>(32767LL);
 if(v_mul_s16(a,b,&r)!=o||r!=(short)e)abort(); if(b_mul_s16(a,b,&q)!=(o?9:7)||q!=(short)e)abort(); if(s_mul_s16(a,b,11,22)!=(o?11:22))abort(); if(z_mul_s16(a,b)!=(o?(short)-1:(short)e))abort();}
__attribute__((noinline)) int v_add_u32(unsigned int a,unsigned int b,unsigned int*r){return __builtin_add_overflow(a,b,r);}
__attribute__((noinline)) int b_add_u32(unsigned int a,unsigned int b,unsigned int*r){if(__builtin_add_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_add_u32(unsigned int a,unsigned int b,int x,int y){unsigned int r; return __builtin_add_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) unsigned int z_add_u32(unsigned int a,unsigned int b){unsigned int r; return __builtin_add_overflow(a,b,&r)?(unsigned int)-1:r;}
static void t_add_u32(ll x,ll y){unsigned int a=x,b=y,r=0,q=0; __typeof__((unsigned long long)0) e=((unsigned long long)a)+b; int o=e>0xffffffffULL;
 if(v_add_u32(a,b,&r)!=o||r!=(unsigned int)e)abort(); if(b_add_u32(a,b,&q)!=(o?9:7)||q!=(unsigned int)e)abort(); if(s_add_u32(a,b,11,22)!=(o?11:22))abort(); if(z_add_u32(a,b)!=(o?(unsigned int)-1:(unsigned int)e))abort();}
__attribute__((noinline)) int v_sub_u32(unsigned int a,unsigned int b,unsigned int*r){return __builtin_sub_overflow(a,b,r);}
__attribute__((noinline)) int b_sub_u32(unsigned int a,unsigned int b,unsigned int*r){if(__builtin_sub_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_sub_u32(unsigned int a,unsigned int b,int x,int y){unsigned int r; return __builtin_sub_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) unsigned int z_sub_u32(unsigned int a,unsigned int b){unsigned int r; return __builtin_sub_overflow(a,b,&r)?(unsigned int)-1:r;}
static void t_sub_u32(ll x,ll y){unsigned int a=x,b=y,r=0,q=0; __typeof__((unsigned long long)0) e=((unsigned long long)a)-b; int o=e>0xffffffffULL;
 if(v_sub_u32(a,b,&r)!=o||r!=(unsigned int)e)abort(); if(b_sub_u32(a,b,&q)!=(o?9:7)||q!=(unsigned int)e)abort(); if(s_sub_u32(a,b,11,22)!=(o?11:22))abort(); if(z_sub_u32(a,b)!=(o?(unsigned int)-1:(unsigned int)e))abort();}
__attribute__((noinline)) int v_mul_u32(unsigned int a,unsigned int b,unsigned int*r){return __builtin_mul_overflow(a,b,r);}
__attribute__((noinline)) int b_mul_u32(unsigned int a,unsigned int b,unsigned int*r){if(__builtin_mul_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_mul_u32(unsigned int a,unsigned int b,int x,int y){unsigned int r; return __builtin_mul_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) unsigned int z_mul_u32(unsigned int a,unsigned int b){unsigned int r; return __builtin_mul_overflow(a,b,&r)?(unsigned int)-1:r;}
static void t_mul_u32(ll x,ll y){unsigned int a=x,b=y,r=0,q=0; __typeof__((unsigned long long)0) e=((unsigned long long)a)*b; int o=e>0xffffffffULL;
 if(v_mul_u32(a,b,&r)!=o||r!=(unsigned int)e)abort(); if(b_mul_u32(a,b,&q)!=(o?9:7)||q!=(unsigned int)e)abort(); if(s_mul_u32(a,b,11,22)!=(o?11:22))abort(); if(z_mul_u32(a,b)!=(o?(unsigned int)-1:(unsigned int)e))abort();}
__attribute__((noinline)) int v_add_s32(int a,int b,int*r){return __builtin_add_overflow(a,b,r);}
__attribute__((noinline)) int b_add_s32(int a,int b,int*r){if(__builtin_add_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_add_s32(int a,int b,int x,int y){int r; return __builtin_add_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) int z_add_s32(int a,int b){int r; return __builtin_add_overflow(a,b,&r)?(int)-1:r;}
static void t_add_s32(ll x,ll y){int a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)+b; int o=e<(-2147483648LL)||e>(2147483647LL);
 if(v_add_s32(a,b,&r)!=o||r!=(int)e)abort(); if(b_add_s32(a,b,&q)!=(o?9:7)||q!=(int)e)abort(); if(s_add_s32(a,b,11,22)!=(o?11:22))abort(); if(z_add_s32(a,b)!=(o?(int)-1:(int)e))abort();}
__attribute__((noinline)) int v_sub_s32(int a,int b,int*r){return __builtin_sub_overflow(a,b,r);}
__attribute__((noinline)) int b_sub_s32(int a,int b,int*r){if(__builtin_sub_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_sub_s32(int a,int b,int x,int y){int r; return __builtin_sub_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) int z_sub_s32(int a,int b){int r; return __builtin_sub_overflow(a,b,&r)?(int)-1:r;}
static void t_sub_s32(ll x,ll y){int a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)-b; int o=e<(-2147483648LL)||e>(2147483647LL);
 if(v_sub_s32(a,b,&r)!=o||r!=(int)e)abort(); if(b_sub_s32(a,b,&q)!=(o?9:7)||q!=(int)e)abort(); if(s_sub_s32(a,b,11,22)!=(o?11:22))abort(); if(z_sub_s32(a,b)!=(o?(int)-1:(int)e))abort();}
__attribute__((noinline)) int v_mul_s32(int a,int b,int*r){return __builtin_mul_overflow(a,b,r);}
__attribute__((noinline)) int b_mul_s32(int a,int b,int*r){if(__builtin_mul_overflow(a,b,r)) bad+=0; else return 7; __asm__ volatile(""); return 9;}
__attribute__((noinline)) int s_mul_s32(int a,int b,int x,int y){int r; return __builtin_mul_overflow(a,b,&r)?x:y;}
__attribute__((noinline)) int z_mul_s32(int a,int b){int r; return __builtin_mul_overflow(a,b,&r)?(int)-1:r;}
static void t_mul_s32(ll x,ll y){int a=x,b=y,r=0,q=0; __typeof__((ll)0) e=((ll)a)*b; int o=e<(-2147483648LL)||e>(2147483647LL);
 if(v_mul_s32(a,b,&r)!=o||r!=(int)e)abort(); if(b_mul_s32(a,b,&q)!=(o?9:7)||q!=(int)e)abort(); if(s_mul_s32(a,b,11,22)!=(o?11:22))abort(); if(z_mul_s32(a,b)!=(o?(int)-1:(int)e))abort();}
int main(void){unsigned i,j; for(i=0;i<N;i++)for(j=0;j<N;j++){t_add_u8(v[i],v[j]); t_sub_u8(v[i],v[j]); t_mul_u8(v[i],v[j]); t_add_s8(v[i],v[j]); t_sub_s8(v[i],v[j]); t_mul_s8(v[i],v[j]); t_add_u16(v[i],v[j]); t_sub_u16(v[i],v[j]); t_mul_u16(v[i],v[j]); t_add_s16(v[i],v[j]); t_sub_s16(v[i],v[j]); t_mul_s16(v[i],v[j]); t_add_u32(v[i],v[j]); t_sub_u32(v[i],v[j]); t_mul_u32(v[i],v[j]); t_add_s32(v[i],v[j]); t_sub_s32(v[i],v[j]); t_mul_s32(v[i],v[j]);} return 0;}
