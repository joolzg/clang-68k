/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Run a flat binary on an emulated 68000 (Musashi) and be strict about it:
   odd word accesses, wild accesses, illegal instructions and privileged
   instructions all fail. The program ends by writing its exit code to EXIT
   and can print by writing characters to PUTC.
   usage: run68000 program.bin [cycle limit] */
#include <stdio.h>
#include <stdlib.h>
#include "m68k.h"
#define RAM 0x100000
#define EXIT 0xf00000
#define PUTC 0xf00004
static unsigned char mem[RAM];
static void die(const char *what, unsigned a) {
  fflush(stdout);
  fprintf(stderr, "%s at %06x, pc %06x\n", what, a, m68k_get_reg(NULL, M68K_REG_PPC));
  exit(125);
}
static unsigned char *at(unsigned a, unsigned n, const char *what) {
  if (n > 1 && (a & 1)) die("address error", a);
  a &= 0xffffff;
  if (a + n > RAM) die(what, a);
  return mem + a;
}
unsigned m68k_read_memory_8(unsigned a) { return *at(a, 1, "bad read"); }
unsigned m68k_read_memory_16(unsigned a) { unsigned char *p = at(a, 2, "bad read"); return p[0] << 8 | p[1]; }
unsigned m68k_read_memory_32(unsigned a) { return m68k_read_memory_16(a) << 16 | m68k_read_memory_16(a + 2); }
void m68k_write_memory_8(unsigned a, unsigned v) {
  if ((a & 0xffffff) == PUTC) { putchar(v & 255); return; }
  *at(a, 1, "bad write") = v;
}
void m68k_write_memory_16(unsigned a, unsigned v) { unsigned char *p = at(a, 2, "bad write"); p[0] = v >> 8; p[1] = v; }
void m68k_write_memory_32(unsigned a, unsigned v) {
  if ((a & 0xffffff) == EXIT) { fflush(stdout); exit(v & 127); }
  m68k_write_memory_16(a, v >> 16); m68k_write_memory_16(a + 2, v);
}
unsigned m68k_read_disassembler_8(unsigned a) { return m68k_read_memory_8(a); }
unsigned m68k_read_disassembler_16(unsigned a) { return m68k_read_memory_16(a); }
unsigned m68k_read_disassembler_32(unsigned a) { return m68k_read_memory_32(a); }
int main(int argc, char **argv) {
  long long limit = argc > 2 ? atoll(argv[2]) : 1000000000LL;
  FILE *f = fopen(argv[1], "rb");
  if (!f || !fread(mem, 1, RAM, f)) { perror(argv[1]); return 2; }
  m68k_init(); m68k_set_cpu_type(M68K_CPU_TYPE_68000); m68k_pulse_reset();
  m68k_execute(1);
  while (limit > 0) {
    unsigned pc = m68k_get_reg(NULL, M68K_REG_PC);
    /* start.S fills the vectors 2..63 with 0x500, 0x504, ... */
    if (pc >= 0x500 && pc < 0x600) { char s[40]; sprintf(s, "exception %u", (pc - 0x500) / 4 + 2); die(s, pc); }
    limit -= m68k_execute(1);
  }
  die("timeout", 0);
}
