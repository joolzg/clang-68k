/* SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception */
/* Run an Atari ST game (flat binary linked at 0x8000) on an emulated 68000 and
   count the cycles it needs, without the time it waits for the next VBL.

   The game waits by polling a variable that the VBL interrupt changes. When the
   same instruction polls one of the given addresses twice in a row, the next VBL
   comes immediately. So the work per frame does not depend on the speed of the
   code, and two builds can be compared exactly.

   usage: run_game game.bin symbols vbls profile dump idle_address...
     symbols   output of nm -n
     profile   gets "cycles function" for every function
     dump      gets the RAM after the last VBL
   env PCPROF: file that gets "address cycles" for every instruction
   env FIRST: first VBL that counts. KEYS: "vbl:hex scancode,..." from the keyboard
   After each VBL comes Timer B, which the games use to show a finished screen. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "m68k.h"
#define RAM 0x100000
static unsigned char mem[RAM];
static unsigned idle[8], nidle, last_pc = -1, vbl_now, vbls, key = 0, key_ready;
static unsigned long long total, *spent, at_pc[RAM / 2];
static struct sym { unsigned a; char n[120]; } *syms; static int nsyms;
static short *owner; static unsigned char io[0x8000];
static const char *keys; static int bus_error;
static void die(const char *w, unsigned a) {
  unsigned pc = m68k_get_reg(NULL, M68K_REG_PPC);
  fprintf(stderr, "%s at %06x, pc %06x (%s), vbl %u\n", w, a, pc, pc < RAM && owner[pc / 2] >= 0 ? syms[owner[pc / 2]].n : "?", vbls);
  exit(125);
}
/* Registers of the TT and the Mega STE: a plain ST has a bus error there, the games
   look for it to find out what machine they run on */
static int no_register(unsigned a) { return (a >= 0xff8400 && a < 0xff8600) || (a >= 0xff8e00 && a < 0xff8f00) || a == 0xff8262; }
static unsigned io_read(unsigned a) {
  if (no_register(a)) { bus_error = 1; return 0; }
  if (a == 0xfffc00) return key_ready ? 0x83 : 0x02;
  if (a == 0xfffc02) { key_ready = 0; return key; }
  if (a == 0xfffc04) return 0x02;
  if (a == 0xfffa01) return key_ready ? 0xa0 : 0xb0; /* colour monitor, no disk */
  if (a == 0xfffa07) return io[a & 0x7fff];
  return 0;
}
static unsigned rd8(unsigned a) {
  a &= 0xffffff;
  if (a < RAM) return mem[a];
  if (a >= 0xff8000) return io_read(a);
  die("bad read", a); return 0;
}
static void poll(unsigned a, unsigned n) {
  for (unsigned i = 0; i < nidle; i++)
    if (idle[i] >= a && idle[i] < a + n) {
      unsigned pc = m68k_get_reg(NULL, M68K_REG_PPC);
      if (pc == last_pc) { vbl_now = 1; last_pc = -1; } else last_pc = pc;
      return;
    }
}
unsigned m68k_read_memory_8(unsigned a) { poll(a & 0xffffff, 1); return rd8(a); }
unsigned m68k_read_memory_16(unsigned a) { if (a & 1) die("address error", a); poll(a & 0xffffff, 2); return rd8(a) << 8 | rd8(a + 1); }
unsigned m68k_read_memory_32(unsigned a) { return m68k_read_memory_16(a) << 16 | m68k_read_memory_16(a + 2); }
void m68k_write_memory_8(unsigned a, unsigned v) { a &= 0xffffff; if (a < RAM) mem[a] = v; else if (a < 0xff8000) die("bad write", a); else if (no_register(a)) bus_error = 1; else io[a & 0x7fff] = v; }
void m68k_write_memory_16(unsigned a, unsigned v) { if (a & 1) die("address error", a); m68k_write_memory_8(a, v >> 8 & 255); m68k_write_memory_8(a + 1, v & 255); }
void m68k_write_memory_32(unsigned a, unsigned v) { m68k_write_memory_16(a, v >> 16); m68k_write_memory_16(a + 2, v & 0xffff); }
unsigned m68k_read_disassembler_8(unsigned a) { return rd8(a); }
unsigned m68k_read_disassembler_16(unsigned a) { return rd8(a) << 8 | rd8(a + 1); }
unsigned m68k_read_disassembler_32(unsigned a) { return m68k_read_disassembler_16(a) << 16 | m68k_read_disassembler_16(a + 2); }
static unsigned long vec(unsigned a) { return (unsigned long)mem[a] << 24 | mem[a + 1] << 16 | mem[a + 2] << 8 | mem[a + 3]; }
/* Take an interrupt if its level is not masked */
static int interrupt(unsigned vector, unsigned level) {
  unsigned sr = m68k_get_reg(NULL, M68K_REG_SR), sp = m68k_get_reg(NULL, M68K_REG_SP);
  if ((sr >> 8 & 7) >= level || !(sr & 0x2000)) return 0;
  m68k_write_memory_32(sp - 4, m68k_get_reg(NULL, M68K_REG_PC));
  m68k_write_memory_16(sp - 6, sr);
  m68k_set_reg(M68K_REG_SP, sp - 6); m68k_set_reg(M68K_REG_PC, vec(vector));
  m68k_set_reg(M68K_REG_SR, (sr & 0xf8ff) | 0x2000 | level << 8);
  return 1;
}
int main(int c, char **v) {
  FILE *f = fopen(v[1], "rb"); size_t size = fread(mem + 0x8000, 1, RAM - 0x8000, f); fclose(f);
  unsigned limit = atoi(v[3]), first = getenv("FIRST") ? atoi(getenv("FIRST")) : 0;
  keys = getenv("KEYS");
  for (int i = 6; i < c && nidle < 8; i++) idle[nidle++] = strtoul(v[i], 0, 16);
  syms = calloc(50000, sizeof *syms); spent = calloc(50000, sizeof *spent); owner = malloc(RAM);
  memset(owner, -1, RAM);
  f = fopen(v[2], "r"); char t, line[300];
  while (fgets(line, sizeof line, f)) if (sscanf(line, "%x %c %119s", &syms[nsyms].a, &t, syms[nsyms].n) == 3 && (t == 't' || t == 'T') && syms[nsyms].n[0] != '.') nsyms++;
  fclose(f);
  for (int i = 0; i < nsyms; i++) for (unsigned a = syms[i].a; a < 0x8000 + size && (i + 1 == nsyms || a < syms[i + 1].a); a += 2) owner[a / 2] = i;
  /* What the ROM would have set: exceptions 2..63 stop us, 1 MB of memory */
  for (int i = 2; i < 64; i++) { mem[i * 4 + 1] = 0; mem[i * 4 + 2] = 0x07; mem[i * 4 + 3] = i * 2; }
  /* The TOS VBL routine and the XBIOS (Getrez, Setscreen) do nothing */
  for (int i = 0; i < 2; i++) { int a = i ? 0x738 : 0x75c; mem[a] = 0x4e; mem[a + 1] = 0x73; }
  mem[0x42e + 1] = RAM >> 16; mem[1] = 0; mem[2] = 0x70; mem[6] = 0x80;
  m68k_init(); m68k_set_cpu_type(M68K_CPU_TYPE_68000); m68k_pulse_reset(); m68k_execute(1);
  m68k_set_reg(M68K_REG_PC, 0x8000); m68k_set_reg(M68K_REG_SR, 0x2700); m68k_set_reg(M68K_REG_SP, 0x7000);
  unsigned long long since = 0; int vbl_due = 0, timer_due = 0;
  while (vbls < limit) {
    unsigned pc = m68k_get_reg(NULL, M68K_REG_PC);
    if (pc == 0x75c) m68k_set_reg(M68K_REG_D0, 0);
    else if (pc >= 0x700 && pc != 0x738 && pc < 0x780) { char s[40]; sprintf(s, "exception %u", (pc - 0x700) / 2); die(s, pc); }
    unsigned n = m68k_execute(1);
    if (bus_error) {
      /* The handler only sees that the stack pointer moved by 14 bytes */
      if (vec(8) < 0x8000) die("bus error", pc);
      bus_error = 0; m68k_set_reg(M68K_REG_SP, m68k_get_reg(NULL, M68K_REG_SP) - 14); m68k_set_reg(M68K_REG_PC, vec(8));
    }
    if (vbls >= first) { total += n; int o = pc < RAM ? owner[pc / 2] : -1; spent[o < 0 ? 49999 : o] += n; if (pc < RAM) at_pc[pc / 2] += n; }
    if ((since += n) > 200000000ull) die("hangs", pc);
    if (vbl_now) {
      vbl_now = 0; since = 0;
      if (vbl_due++ > 1000000) die("waits for a VBL that is masked or not set up", m68k_get_reg(NULL, M68K_REG_SR) << 16 | vec(0x70));
    }
    if (vbl_due && vec(0x70) >= 0x8000 && interrupt(0x70, 4)) {
      vbl_due = 0; vbls++; timer_due = 1;
      unsigned at, code; int used;
      if (keys && sscanf(keys, "%u:%x%n", &at, &code, &used) == 2 && vbls >= at) {
        keys += used; keys += *keys == ','; key = code; key_ready = 1;
      }
    } else if (timer_due && (m68k_get_reg(NULL, M68K_REG_SR) >> 8 & 7) < 4) {
      timer_due = 0;
      if ((io[0x7a07] & 1) && vec(0x120) >= 0x8000) interrupt(0x120, 6);
    } else if (key_ready && vec(0x118) >= 0x8000) interrupt(0x118, 6);
  }
  f = fopen(v[4], "w");
  for (int i = 0; i < 50000; i++) if (spent[i]) fprintf(f, "%llu %s\n", spent[i], i == 49999 ? "?generated" : syms[i].n);
  fclose(f);
  if (getenv("PCPROF")) {
    f = fopen(getenv("PCPROF"), "w");
    for (int i = 0; i < RAM / 2; i++) if (at_pc[i]) fprintf(f, "%x %llu\n", i * 2, at_pc[i]);
    fclose(f);
  }
  f = fopen(v[5], "wb"); fwrite(mem, 1, RAM, f); fclose(f);
  printf("%llu\n", total / (limit - first));
  return 0;
}
