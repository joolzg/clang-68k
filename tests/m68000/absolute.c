/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Fixed addresses, such as hardware registers. abi.sh compares the code from clang's own assembler and from GNU as. */
#define B(a) (*(volatile unsigned char *)(a))
#define W(a) (*(volatile unsigned short *)(a))
#define L(a) (*(volatile unsigned long *)(a))
struct s { int a, b, c; };
void store(int x) { B(0xfffffa07) = x; W(0xffff8260) = 7; L(0x4f2) = x; L(0x12345678) = x; }
int load(void) { return ((volatile struct s *)0)->c + B(0xfffffa07) + W(0x8000); }
void change(void) { B(0xfffffa09) |= 32; W(0xffff8240)++; L(0x4ba) -= 9; W(0xffff8242) = B(0xfffffa01) & 32; }
void assembly(void) { __asm__ volatile("move.b #1,%0" : "=m"(B(0xfffffa07))); __asm__ volatile("tst.l %0" : : "m"(L(0x4f2))); }
void call(void) { ((void (*)(void))0xfc0030)(); }
