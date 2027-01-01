/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Interrupt handlers must not change any register and return with RTE. The handlers are called with
   TRAP #1, with known values in all registers. Normal functions must preserve %d2-%d7 and %a2-%a6.
   Can also be compiled with gcc. */
extern void abort(void);
#define NOINLINE __attribute__((noinline))
#define CHECK(x) do { if (!(x)) abort(); } while (0)
#define HANDLER __attribute__((interrupt_handler))

unsigned pattern[15], after[15];
unsigned short after_sr;
void (*function)(void);
void do_trap(void), do_call(void);
asm("	.text\n"
    "	.macro	run	name, instruction\n"
    "\\name:	movem.l	%d2-%d7/%a2-%a6,-(%sp)\n"
    "	movem.l	pattern,%d0-%d7/%a0-%a6\n"
    "	move.w	#0x1f,%ccr\n"
    "	\\instruction\n"
    "	move.w	%sr,after_sr\n"
    "	movem.l	%d0-%d7/%a0-%a6,after\n"
    "	movem.l	(%sp)+,%d2-%d7/%a2-%a6\n"
    "	rts\n"
    "	.endm\n"
    "	run	do_trap, \"trap #1\"\n"
    "	run	do_call, \"jsr call_function\"\n"
    "call_function:	move.l	function,-(%sp)\n"
    "	rts\n");

volatile int ticks, flag, g1, g2, g3, g4;
volatile char bytes[4];
volatile long long wide = 1234567890123LL;
int numbers[8] = {1, 2, 3, 4, 5, 6, 7, 8}, copy[8], size = 5;

NOINLINE void tick(void) { ticks++; g1 = g2 * 3; }
NOINLINE int many(int a, int b, int c, int d) { return a + b * 2 + c * 3 + d * 4; }
NOINLINE void fill(char *a, char *b, int n) {
  CHECK(((unsigned)a & 15) == 0);
  for (int i = 0; i < n; i++) a[i] = b[i] = i;
}

HANDLER void h_empty(void) {}
HANDLER void h_leaf(void) { ticks++; }
HANDLER void h_constant(void) { flag = 5; }
HANDLER void h_constants(void) { g1 = 1; g2 = 100; g3 = 70000; g4 = 1; bytes[0] = 3; bytes[2] = 9; }
HANDLER void h_tail(void) { tick(); }
HANDLER void h_pointer(void) { if (flag) function(); }
HANDLER void h_calls(void) { tick(); if (ticks & 1) tick(); g3 = many(ticks, 2, g1, 4); }
HANDLER void h_loop(void) { int s = 0; for (int i = 0; i < 8; i++) s += numbers[i] * i; g4 = s; }
HANDLER void h_copy(void) { __builtin_memcpy(copy, numbers, sizeof copy); }
HANDLER void h_wide(void) { wide = wide / 1000 + g1; }
HANDLER void h_frame(void) { volatile char a[3000]; a[1] = 4; a[2999] = 5; flag = a[1] + a[2999]; }
HANDLER void h_aligned(void) { _Alignas(16) char a[32]; char b[32]; fill(a, b, 32); flag = a[9] + b[31]; }
HANDLER void h_variable(void) { char a[size + 16], b[size]; char *p = (char *)(((unsigned)a + 15) & ~15u); fill(p, b, size); flag = b[4]; }
HANDLER void h_both(void) { _Alignas(16) char a[32]; char b[size]; fill(a, b, size); flag = a[1] + b[4]; }
HANDLER void h_asm(void) { asm volatile("moveq #1,%%d1\n\tsub.l %%a1,%%a1\n\tmoveq #2,%%d5" ::: "d1", "a1", "d5", "cc"); }

NOINLINE void n_aligned(void) { _Alignas(16) char a[32]; char b[32]; fill(a, b, 32); flag = a[9] + b[31]; }
NOINLINE void n_both(void) { _Alignas(16) char a[32]; char b[size]; fill(a, b, size); flag = a[1] + b[4]; }
NOINLINE void n_calls(void) { g3 = many(g1, g2, g3, g4) + many(g4, g3, g2, g1); }

static void check_registers(int is_handler) {
  for (int i = 0; i < 15; i++)
    if (is_handler || (i != 0 && i != 1 && i != 8 && i != 9)) CHECK(after[i] == pattern[i]);
  if (is_handler) CHECK((after_sr & 31) == 31 && !(after_sr & 0x2000));
}
static void trap(void (*handler)(void)) {
  *(void (*volatile *)(void))0x84 = handler;
  asm volatile("" ::: "memory");
  do_trap();
  check_registers(1);
}
static void call(void (*f)(void)) { function = f; do_call(); check_registers(0); }

int main(void) {
  for (int i = 0; i < 15; i++) pattern[i] = 0x9abc1357u + 0x01020304u * i;
  trap(h_empty);
  trap(h_leaf); CHECK(ticks == 1);
  trap(h_constant); CHECK(flag == 5);
  trap(h_constants); CHECK(g1 == 1 && g2 == 100 && g3 == 70000 && g4 == 1 && bytes[0] == 3 && bytes[2] == 9);
  trap(h_tail); CHECK(ticks == 2 && g1 == 300);
  function = tick; trap(h_pointer); CHECK(ticks == 3);
  trap(h_calls); CHECK(ticks == 4 && g3 == 4 + 4 + 900 + 16);
  trap(h_loop); CHECK(g4 == 168);
  trap(h_copy); CHECK(copy[0] == 1 && copy[7] == 8);
  trap(h_wide); CHECK(wide == 1234567890LL + 300);
  trap(h_frame); CHECK(flag == 9);
  trap(h_aligned); CHECK(flag == 40);
  trap(h_variable); CHECK(flag == 4);
  trap(h_both); CHECK(flag == 5);
  trap(h_asm);
  call(n_aligned); CHECK(flag == 40);
  call(n_both); CHECK(flag == 5);
  call(n_calls);
  return 0;
}
