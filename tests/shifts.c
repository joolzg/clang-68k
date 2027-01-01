/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
extern void abort(void);
#define N __attribute__((noinline))
typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8; typedef int s32; typedef short s16; typedef signed char s8;
static const u32 V[] = {0,1,2,0x7f,0x80,0xff,0x100,0x7fff,0x8000,0xffff,0x10000,0x12345678,0x7fffffff,0x80000000u,0x80000001u,0xffff0000u,0xffff8000u,0xffffffffu,0xdeadbeefu,0x00ff00ffu,0xa5a5a5a5u};
/* one bit at a time */
N u32 shl(u32 x,int n){ while(n--) x+=x; return x; }
N u32 shr(u32 x,int n){ while(n--) x=x/2; return x; }
N u32 sar(u32 x,int n){ while(n--) x=(x/2)|(x&0x80000000u); return x; }
N u32 a1(s32 x){return x>>1;} N u32 b1(u32 x){return x>>1;} N u32 c1(u32 x){return x<<1;}
N u16 d1(s16 x){return x>>1;} N u16 e1(u16 x){return x>>1;} N u16 f1(u16 x){return x<<1;} N u32 g1(u16 x){return x>>1;} N u16 h1(u32 x){return x>>17;} N u16 k1(s32 x){return x>>16;} N u8 t1(const u8*p,u16 x){return p[(u16)(x>>1)&255];}
N u8 p1(s8 x){return x>>1;} N u8 q1(u8 x){return x>>1;} N u8 r1(u8 x){return x<<1;}
N u32 a2(s32 x){return x>>2;} N u32 b2(u32 x){return x>>2;} N u32 c2(u32 x){return x<<2;}
N u16 d2(s16 x){return x>>2;} N u16 e2(u16 x){return x>>2;} N u16 f2(u16 x){return x<<2;} N u32 g2(u16 x){return x>>2;} N u16 h2(u32 x){return x>>18;} N u16 k2(s32 x){return x>>17;} N u8 t2(const u8*p,u16 x){return p[(u16)(x>>2)&255];}
N u8 p2(s8 x){return x>>2;} N u8 q2(u8 x){return x>>2;} N u8 r2(u8 x){return x<<2;}
N u32 a3(s32 x){return x>>3;} N u32 b3(u32 x){return x>>3;} N u32 c3(u32 x){return x<<3;}
N u16 d3(s16 x){return x>>3;} N u16 e3(u16 x){return x>>3;} N u16 f3(u16 x){return x<<3;} N u32 g3(u16 x){return x>>3;} N u16 h3(u32 x){return x>>19;} N u16 k3(s32 x){return x>>18;} N u8 t3(const u8*p,u16 x){return p[(u16)(x>>3)&255];}
N u8 p3(s8 x){return x>>3;} N u8 q3(u8 x){return x>>3;} N u8 r3(u8 x){return x<<3;}
N u32 a4(s32 x){return x>>4;} N u32 b4(u32 x){return x>>4;} N u32 c4(u32 x){return x<<4;}
N u16 d4(s16 x){return x>>4;} N u16 e4(u16 x){return x>>4;} N u16 f4(u16 x){return x<<4;} N u32 g4(u16 x){return x>>4;} N u16 h4(u32 x){return x>>20;} N u16 k4(s32 x){return x>>19;} N u8 t4(const u8*p,u16 x){return p[(u16)(x>>4)&255];}
N u8 p4(s8 x){return x>>4;} N u8 q4(u8 x){return x>>4;} N u8 r4(u8 x){return x<<4;}
N u32 a5(s32 x){return x>>5;} N u32 b5(u32 x){return x>>5;} N u32 c5(u32 x){return x<<5;}
N u16 d5(s16 x){return x>>5;} N u16 e5(u16 x){return x>>5;} N u16 f5(u16 x){return x<<5;} N u32 g5(u16 x){return x>>5;} N u16 h5(u32 x){return x>>21;} N u16 k5(s32 x){return x>>20;} N u8 t5(const u8*p,u16 x){return p[(u16)(x>>5)&255];}
N u8 p5(s8 x){return x>>5;} N u8 q5(u8 x){return x>>5;} N u8 r5(u8 x){return x<<5;}
N u32 a6(s32 x){return x>>6;} N u32 b6(u32 x){return x>>6;} N u32 c6(u32 x){return x<<6;}
N u16 d6(s16 x){return x>>6;} N u16 e6(u16 x){return x>>6;} N u16 f6(u16 x){return x<<6;} N u32 g6(u16 x){return x>>6;} N u16 h6(u32 x){return x>>22;} N u16 k6(s32 x){return x>>21;} N u8 t6(const u8*p,u16 x){return p[(u16)(x>>6)&255];}
N u8 p6(s8 x){return x>>6;} N u8 q6(u8 x){return x>>6;} N u8 r6(u8 x){return x<<6;}
N u32 a7(s32 x){return x>>7;} N u32 b7(u32 x){return x>>7;} N u32 c7(u32 x){return x<<7;}
N u16 d7(s16 x){return x>>7;} N u16 e7(u16 x){return x>>7;} N u16 f7(u16 x){return x<<7;} N u32 g7(u16 x){return x>>7;} N u16 h7(u32 x){return x>>23;} N u16 k7(s32 x){return x>>22;} N u8 t7(const u8*p,u16 x){return p[(u16)(x>>7)&255];}
N u8 p7(s8 x){return x>>7;} N u8 q7(u8 x){return x>>7;} N u8 r7(u8 x){return x<<7;}
N u32 a8(s32 x){return x>>8;} N u32 b8(u32 x){return x>>8;} N u32 c8(u32 x){return x<<8;}
N u16 d8(s16 x){return x>>8;} N u16 e8(u16 x){return x>>8;} N u16 f8(u16 x){return x<<8;} N u32 g8(u16 x){return x>>8;} N u16 h8(u32 x){return x>>24;} N u16 k8(s32 x){return x>>23;} N u8 t8(const u8*p,u16 x){return p[(u16)(x>>8)&255];}
N u32 a9(s32 x){return x>>9;} N u32 b9(u32 x){return x>>9;} N u32 c9(u32 x){return x<<9;}
N u16 d9(s16 x){return x>>9;} N u16 e9(u16 x){return x>>9;} N u16 f9(u16 x){return x<<9;} N u32 g9(u16 x){return x>>9;} N u16 h9(u32 x){return x>>25;} N u16 k9(s32 x){return x>>24;} N u8 t9(const u8*p,u16 x){return p[(u16)(x>>9)&255];}
N u32 a10(s32 x){return x>>10;} N u32 b10(u32 x){return x>>10;} N u32 c10(u32 x){return x<<10;}
N u16 d10(s16 x){return x>>10;} N u16 e10(u16 x){return x>>10;} N u16 f10(u16 x){return x<<10;} N u32 g10(u16 x){return x>>10;} N u16 h10(u32 x){return x>>26;} N u16 k10(s32 x){return x>>25;} N u8 t10(const u8*p,u16 x){return p[(u16)(x>>10)&255];}
N u32 a11(s32 x){return x>>11;} N u32 b11(u32 x){return x>>11;} N u32 c11(u32 x){return x<<11;}
N u16 d11(s16 x){return x>>11;} N u16 e11(u16 x){return x>>11;} N u16 f11(u16 x){return x<<11;} N u32 g11(u16 x){return x>>11;} N u16 h11(u32 x){return x>>27;} N u16 k11(s32 x){return x>>26;} N u8 t11(const u8*p,u16 x){return p[(u16)(x>>11)&255];}
N u32 a12(s32 x){return x>>12;} N u32 b12(u32 x){return x>>12;} N u32 c12(u32 x){return x<<12;}
N u16 d12(s16 x){return x>>12;} N u16 e12(u16 x){return x>>12;} N u16 f12(u16 x){return x<<12;} N u32 g12(u16 x){return x>>12;} N u16 h12(u32 x){return x>>28;} N u16 k12(s32 x){return x>>27;} N u8 t12(const u8*p,u16 x){return p[(u16)(x>>12)&255];}
N u32 a13(s32 x){return x>>13;} N u32 b13(u32 x){return x>>13;} N u32 c13(u32 x){return x<<13;}
N u16 d13(s16 x){return x>>13;} N u16 e13(u16 x){return x>>13;} N u16 f13(u16 x){return x<<13;} N u32 g13(u16 x){return x>>13;} N u16 h13(u32 x){return x>>29;} N u16 k13(s32 x){return x>>28;} N u8 t13(const u8*p,u16 x){return p[(u16)(x>>13)&255];}
N u32 a14(s32 x){return x>>14;} N u32 b14(u32 x){return x>>14;} N u32 c14(u32 x){return x<<14;}
N u16 d14(s16 x){return x>>14;} N u16 e14(u16 x){return x>>14;} N u16 f14(u16 x){return x<<14;} N u32 g14(u16 x){return x>>14;} N u16 h14(u32 x){return x>>30;} N u16 k14(s32 x){return x>>29;} N u8 t14(const u8*p,u16 x){return p[(u16)(x>>14)&255];}
N u32 a15(s32 x){return x>>15;} N u32 b15(u32 x){return x>>15;} N u32 c15(u32 x){return x<<15;}
N u16 d15(s16 x){return x>>15;} N u16 e15(u16 x){return x>>15;} N u16 f15(u16 x){return x<<15;} N u32 g15(u16 x){return x>>15;} N u16 h15(u32 x){return x>>31;} N u16 k15(s32 x){return x>>30;} N u8 t15(const u8*p,u16 x){return p[(u16)(x>>15)&255];}
N u32 a16(s32 x){return x>>16;} N u32 b16(u32 x){return x>>16;} N u32 c16(u32 x){return x<<16;}
N u32 a17(s32 x){return x>>17;} N u32 b17(u32 x){return x>>17;} N u32 c17(u32 x){return x<<17;}
N u32 a18(s32 x){return x>>18;} N u32 b18(u32 x){return x>>18;} N u32 c18(u32 x){return x<<18;}
N u32 a19(s32 x){return x>>19;} N u32 b19(u32 x){return x>>19;} N u32 c19(u32 x){return x<<19;}
N u32 a20(s32 x){return x>>20;} N u32 b20(u32 x){return x>>20;} N u32 c20(u32 x){return x<<20;}
N u32 a21(s32 x){return x>>21;} N u32 b21(u32 x){return x>>21;} N u32 c21(u32 x){return x<<21;}
N u32 a22(s32 x){return x>>22;} N u32 b22(u32 x){return x>>22;} N u32 c22(u32 x){return x<<22;}
N u32 a23(s32 x){return x>>23;} N u32 b23(u32 x){return x>>23;} N u32 c23(u32 x){return x<<23;}
N u32 a24(s32 x){return x>>24;} N u32 b24(u32 x){return x>>24;} N u32 c24(u32 x){return x<<24;}
N u32 a25(s32 x){return x>>25;} N u32 b25(u32 x){return x>>25;} N u32 c25(u32 x){return x<<25;}
N u32 a26(s32 x){return x>>26;} N u32 b26(u32 x){return x>>26;} N u32 c26(u32 x){return x<<26;}
N u32 a27(s32 x){return x>>27;} N u32 b27(u32 x){return x>>27;} N u32 c27(u32 x){return x<<27;}
N u32 a28(s32 x){return x>>28;} N u32 b28(u32 x){return x>>28;} N u32 c28(u32 x){return x<<28;}
N u32 a29(s32 x){return x>>29;} N u32 b29(u32 x){return x>>29;} N u32 c29(u32 x){return x<<29;}
N u32 a30(s32 x){return x>>30;} N u32 b30(u32 x){return x>>30;} N u32 c30(u32 x){return x<<30;}
N u32 a31(s32 x){return x>>31;} N u32 b31(u32 x){return x>>31;} N u32 c31(u32 x){return x<<31;}
N u32 ab(s32 x){return x<0?-(u32)x:x;} N s16 aw(s16 x){return x<0?-x:x;} N s8 at(s8 x){return x<0?-x:x;}
N u32 m1(u32 x){return x&0xffff;} N u32 m2(u32 x){return x&0xffff0000u;} N u32 m3(u32 x){return x>>16;}
N u16 fm(u32 h,u32 l){return ((h<<16)+l)>>16;} N s16 fs(u32 h,u32 l){return (s32)((h<<16)+l)>>16;} N u8 ft(u32 h,u32 l){return ((h<<16)+l)>>20;}
/* the upper parts must survive */
N u32 up(u32 x){ return (x&0xffffff00u)|(u8)((s8)x>>7); } N u32 uw(u32 x){ return (x&0xffff0000u)|(u16)((s16)x>>15); }
static u8 T[256];
int main(void){ u32 i,j,x; for(i=0;i<256;i++)T[i]=i*3; for(i=0;i<sizeof V/sizeof*V;i++){ u32 v=V[i];
if(a1(v)!=sar(v,1)||b1(v)!=shr(v,1)||c1(v)!=shl(v,1))abort();
if(d1(v)!=(u16)sar((s32)(s16)v,1)||e1(v)!=shr((u16)v,1)||f1(v)!=(u16)shl(v,1)||g1(v)!=shr((u16)v,1)||h1(v)!=(u16)shr(v,17)||k1(v)!=(u16)sar(v,16)||t1(T,v)!=(u8)(shr((u16)v,1)*3))abort();
if(p1(v)!=(u8)sar((s32)(s8)v,1)||q1(v)!=shr((u8)v,1)||r1(v)!=(u8)shl(v,1))abort();
if(a2(v)!=sar(v,2)||b2(v)!=shr(v,2)||c2(v)!=shl(v,2))abort();
if(d2(v)!=(u16)sar((s32)(s16)v,2)||e2(v)!=shr((u16)v,2)||f2(v)!=(u16)shl(v,2)||g2(v)!=shr((u16)v,2)||h2(v)!=(u16)shr(v,18)||k2(v)!=(u16)sar(v,17)||t2(T,v)!=(u8)(shr((u16)v,2)*3))abort();
if(p2(v)!=(u8)sar((s32)(s8)v,2)||q2(v)!=shr((u8)v,2)||r2(v)!=(u8)shl(v,2))abort();
if(a3(v)!=sar(v,3)||b3(v)!=shr(v,3)||c3(v)!=shl(v,3))abort();
if(d3(v)!=(u16)sar((s32)(s16)v,3)||e3(v)!=shr((u16)v,3)||f3(v)!=(u16)shl(v,3)||g3(v)!=shr((u16)v,3)||h3(v)!=(u16)shr(v,19)||k3(v)!=(u16)sar(v,18)||t3(T,v)!=(u8)(shr((u16)v,3)*3))abort();
if(p3(v)!=(u8)sar((s32)(s8)v,3)||q3(v)!=shr((u8)v,3)||r3(v)!=(u8)shl(v,3))abort();
if(a4(v)!=sar(v,4)||b4(v)!=shr(v,4)||c4(v)!=shl(v,4))abort();
if(d4(v)!=(u16)sar((s32)(s16)v,4)||e4(v)!=shr((u16)v,4)||f4(v)!=(u16)shl(v,4)||g4(v)!=shr((u16)v,4)||h4(v)!=(u16)shr(v,20)||k4(v)!=(u16)sar(v,19)||t4(T,v)!=(u8)(shr((u16)v,4)*3))abort();
if(p4(v)!=(u8)sar((s32)(s8)v,4)||q4(v)!=shr((u8)v,4)||r4(v)!=(u8)shl(v,4))abort();
if(a5(v)!=sar(v,5)||b5(v)!=shr(v,5)||c5(v)!=shl(v,5))abort();
if(d5(v)!=(u16)sar((s32)(s16)v,5)||e5(v)!=shr((u16)v,5)||f5(v)!=(u16)shl(v,5)||g5(v)!=shr((u16)v,5)||h5(v)!=(u16)shr(v,21)||k5(v)!=(u16)sar(v,20)||t5(T,v)!=(u8)(shr((u16)v,5)*3))abort();
if(p5(v)!=(u8)sar((s32)(s8)v,5)||q5(v)!=shr((u8)v,5)||r5(v)!=(u8)shl(v,5))abort();
if(a6(v)!=sar(v,6)||b6(v)!=shr(v,6)||c6(v)!=shl(v,6))abort();
if(d6(v)!=(u16)sar((s32)(s16)v,6)||e6(v)!=shr((u16)v,6)||f6(v)!=(u16)shl(v,6)||g6(v)!=shr((u16)v,6)||h6(v)!=(u16)shr(v,22)||k6(v)!=(u16)sar(v,21)||t6(T,v)!=(u8)(shr((u16)v,6)*3))abort();
if(p6(v)!=(u8)sar((s32)(s8)v,6)||q6(v)!=shr((u8)v,6)||r6(v)!=(u8)shl(v,6))abort();
if(a7(v)!=sar(v,7)||b7(v)!=shr(v,7)||c7(v)!=shl(v,7))abort();
if(d7(v)!=(u16)sar((s32)(s16)v,7)||e7(v)!=shr((u16)v,7)||f7(v)!=(u16)shl(v,7)||g7(v)!=shr((u16)v,7)||h7(v)!=(u16)shr(v,23)||k7(v)!=(u16)sar(v,22)||t7(T,v)!=(u8)(shr((u16)v,7)*3))abort();
if(p7(v)!=(u8)sar((s32)(s8)v,7)||q7(v)!=shr((u8)v,7)||r7(v)!=(u8)shl(v,7))abort();
if(a8(v)!=sar(v,8)||b8(v)!=shr(v,8)||c8(v)!=shl(v,8))abort();
if(d8(v)!=(u16)sar((s32)(s16)v,8)||e8(v)!=shr((u16)v,8)||f8(v)!=(u16)shl(v,8)||g8(v)!=shr((u16)v,8)||h8(v)!=(u16)shr(v,24)||k8(v)!=(u16)sar(v,23)||t8(T,v)!=(u8)(shr((u16)v,8)*3))abort();
if(a9(v)!=sar(v,9)||b9(v)!=shr(v,9)||c9(v)!=shl(v,9))abort();
if(d9(v)!=(u16)sar((s32)(s16)v,9)||e9(v)!=shr((u16)v,9)||f9(v)!=(u16)shl(v,9)||g9(v)!=shr((u16)v,9)||h9(v)!=(u16)shr(v,25)||k9(v)!=(u16)sar(v,24)||t9(T,v)!=(u8)(shr((u16)v,9)*3))abort();
if(a10(v)!=sar(v,10)||b10(v)!=shr(v,10)||c10(v)!=shl(v,10))abort();
if(d10(v)!=(u16)sar((s32)(s16)v,10)||e10(v)!=shr((u16)v,10)||f10(v)!=(u16)shl(v,10)||g10(v)!=shr((u16)v,10)||h10(v)!=(u16)shr(v,26)||k10(v)!=(u16)sar(v,25)||t10(T,v)!=(u8)(shr((u16)v,10)*3))abort();
if(a11(v)!=sar(v,11)||b11(v)!=shr(v,11)||c11(v)!=shl(v,11))abort();
if(d11(v)!=(u16)sar((s32)(s16)v,11)||e11(v)!=shr((u16)v,11)||f11(v)!=(u16)shl(v,11)||g11(v)!=shr((u16)v,11)||h11(v)!=(u16)shr(v,27)||k11(v)!=(u16)sar(v,26)||t11(T,v)!=(u8)(shr((u16)v,11)*3))abort();
if(a12(v)!=sar(v,12)||b12(v)!=shr(v,12)||c12(v)!=shl(v,12))abort();
if(d12(v)!=(u16)sar((s32)(s16)v,12)||e12(v)!=shr((u16)v,12)||f12(v)!=(u16)shl(v,12)||g12(v)!=shr((u16)v,12)||h12(v)!=(u16)shr(v,28)||k12(v)!=(u16)sar(v,27)||t12(T,v)!=(u8)(shr((u16)v,12)*3))abort();
if(a13(v)!=sar(v,13)||b13(v)!=shr(v,13)||c13(v)!=shl(v,13))abort();
if(d13(v)!=(u16)sar((s32)(s16)v,13)||e13(v)!=shr((u16)v,13)||f13(v)!=(u16)shl(v,13)||g13(v)!=shr((u16)v,13)||h13(v)!=(u16)shr(v,29)||k13(v)!=(u16)sar(v,28)||t13(T,v)!=(u8)(shr((u16)v,13)*3))abort();
if(a14(v)!=sar(v,14)||b14(v)!=shr(v,14)||c14(v)!=shl(v,14))abort();
if(d14(v)!=(u16)sar((s32)(s16)v,14)||e14(v)!=shr((u16)v,14)||f14(v)!=(u16)shl(v,14)||g14(v)!=shr((u16)v,14)||h14(v)!=(u16)shr(v,30)||k14(v)!=(u16)sar(v,29)||t14(T,v)!=(u8)(shr((u16)v,14)*3))abort();
if(a15(v)!=sar(v,15)||b15(v)!=shr(v,15)||c15(v)!=shl(v,15))abort();
if(d15(v)!=(u16)sar((s32)(s16)v,15)||e15(v)!=shr((u16)v,15)||f15(v)!=(u16)shl(v,15)||g15(v)!=shr((u16)v,15)||h15(v)!=(u16)shr(v,31)||k15(v)!=(u16)sar(v,30)||t15(T,v)!=(u8)(shr((u16)v,15)*3))abort();
if(a16(v)!=sar(v,16)||b16(v)!=shr(v,16)||c16(v)!=shl(v,16))abort();
if(a17(v)!=sar(v,17)||b17(v)!=shr(v,17)||c17(v)!=shl(v,17))abort();
if(a18(v)!=sar(v,18)||b18(v)!=shr(v,18)||c18(v)!=shl(v,18))abort();
if(a19(v)!=sar(v,19)||b19(v)!=shr(v,19)||c19(v)!=shl(v,19))abort();
if(a20(v)!=sar(v,20)||b20(v)!=shr(v,20)||c20(v)!=shl(v,20))abort();
if(a21(v)!=sar(v,21)||b21(v)!=shr(v,21)||c21(v)!=shl(v,21))abort();
if(a22(v)!=sar(v,22)||b22(v)!=shr(v,22)||c22(v)!=shl(v,22))abort();
if(a23(v)!=sar(v,23)||b23(v)!=shr(v,23)||c23(v)!=shl(v,23))abort();
if(a24(v)!=sar(v,24)||b24(v)!=shr(v,24)||c24(v)!=shl(v,24))abort();
if(a25(v)!=sar(v,25)||b25(v)!=shr(v,25)||c25(v)!=shl(v,25))abort();
if(a26(v)!=sar(v,26)||b26(v)!=shr(v,26)||c26(v)!=shl(v,26))abort();
if(a27(v)!=sar(v,27)||b27(v)!=shr(v,27)||c27(v)!=shl(v,27))abort();
if(a28(v)!=sar(v,28)||b28(v)!=shr(v,28)||c28(v)!=shl(v,28))abort();
if(a29(v)!=sar(v,29)||b29(v)!=shr(v,29)||c29(v)!=shl(v,29))abort();
if(a30(v)!=sar(v,30)||b30(v)!=shr(v,30)||c30(v)!=shl(v,30))abort();
if(a31(v)!=sar(v,31)||b31(v)!=shr(v,31)||c31(v)!=shl(v,31))abort();
u32 s=sar(v,31); if(ab(v)!=(v^s)-s)abort(); if((u16)aw(v)!=(u16)((v&0x8000)?0-v:v))abort(); if((u8)at(v)!=(u8)((v&0x80)?0-v:v))abort();
if(m1(v)!=shr(shl(v,16),16)||m2(v)!=shl(shr(v,16),16)||m3(v)!=shr(v,16))abort();
if(up(v)!=(shl(shr(v,8),8)|((v&0x80)?255:0))||uw(v)!=(shl(shr(v,16),16)|((v&0x8000)?65535:0)))abort();
for(j=0;j<sizeof V/sizeof*V;j++){ x=shl(V[j],16)+v; if(fm(V[j],v)!=shr(x,16)||(u16)fs(V[j],v)!=shr(x,16)||ft(V[j],v)!=(u8)shr(x,20))abort(); } }
return 0; }
