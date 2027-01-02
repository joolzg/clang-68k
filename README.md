# clang for the Motorola 68000 family

Scripts and patches to build clang 23.1.8 with LLVM's experimental M68k backend,
including fixes for several bugs that made the stock release generate wrong code.

Licence: [Apache 2.0 with LLVM Exceptions](LICENSE.txt), the same as LLVM and clang.

**Status: experimental.** C and simple C++ work in our tests on 68000 (Atari ST,
Amiga), on 68020/68040 Linux and on ColdFire. Two complete Atari ST games run when built with
it. Read [Known problems](#known-problems) before relying on it.

**If you built a version without patch 0035, rebuild.** All earlier versions contain bugs that
silently generate wrong code; the last ones were fixed in 0032 and 0035. `./build.sh` adds all new
patches to an existing checkout. Recompile your programs as well, and everything if the version was
older than 0012: 0009 and 0012 changed how arguments are passed.

## Build

Needs git, cmake, ninja, gcc/g++, mold, ccache, about 11 GB of disk, and the GNU
m68k cross tools (LLVM's linker does not support M68k). On Debian/Ubuntu:

    sudo apt install git cmake ninja-build g++ mold ccache g++-m68k-linux-gnu qemu-user
    ./build.sh            # JOBS=4 ./build.sh to use fewer cores

This clones LLVM, applies `patches/`, and installs into `./install`. The first
build took about an hour with 10 jobs on a 12-thread machine.

## Use

### 68000: Atari ST, Amiga

    install/bin/clang --target=m68k-linux-gnu -mcpu=68000 -O2 -ffreestanding \
      -fno-pic -Xclang -mcmodel=large -c game.c
    m68k-linux-gnu-ld -T your.ld startup.o game.o install/lib/m68k/libclang_rt68000.a

Startup code, linker script and conversion to a TOS or Amiga program are up to
you. `libclang_rt68000.a` has 32 and 64-bit multiplication and division, software
floating point, and `memcpy`, `memmove`, `memset`, `memcmp`, `bcmp`.

### 68020 and later: Linux

    install/bin/clang -mcpu=68020 -O2 -fno-pic -Xclang -mcmodel=large -c hello.c
    m68k-linux-gnu-gcc -static hello.o -lm -o hello
    qemu-m68k ./hello

The default code model reaches data with 16-bit offsets, which overflow in large
programs. `-fno-pic -Xclang -mcmodel=large` avoids that.

The 68020 and 68030 use a 68881 or 68882, the 68040 and 68060 their own FPU. `-m68881` does this for a 68000
as well. As with gcc, a 68881 calculates with 80 bits and rounds only when it stores a number. With `-msoft-float`
no FPU is needed: then link `install/lib/m68k/libclang_softfp.a` and a C library that was built the same way.

### ColdFire

    install/bin/clang --target=m68k-linux-gnu -mcpu=5206 -O2 -ffreestanding -msoft-float \
      -fno-pic -Xclang -mcmodel=large -c program.c
    m68k-linux-gnu-ld -T your.ld startup.o program.o install/lib/m68k/libclang_rtcf.a

`-mcpu=` takes all 102 ColdFire names of gcc, from `51` to `548x`, and defines the same macros. The hardware
division and the additional instructions of ISA_A+, ISA_B and ISA_C are used if the CPU has them. The FPU of the
5470 to 5485 is not used yet: compile everything with `-msoft-float`, also with gcc, so that all files
return `float` and `double` in `%d0`. `libclang_rtcf.a` has the same functions as the library for the 68000.

### C++

C++ exceptions work on Linux since patch 0016. There is no C++ library or exception
support for a bare 68000: use `-fno-exceptions -fno-rtti` there.

### Listing with the C source

`-g` does not change the code, so a listing shows what really runs:

    install/bin/clang --target=m68k-linux-gnu -mcpu=68000 -O2 -gdwarf-4 -ffreestanding \
      -fno-pic -Xclang -mcmodel=large -c game.c
    m68k-linux-gnu-objdump -d -S -m m68k:68000 game.o

Plain `-g` works as well, but GNU objdump then reports a harmless "DWARF error".

## Compared with gcc

Two Atari ST games in C and assembly, built by gcc and by this clang with the
same assembler files at -O2, on a cycle-counting 68000 emulator (`bench/`), Musashi with
its wrong instruction times corrected by comparison with Hatari. Both
builds have the same game state after 1500 and 8000 frames, and both clang builds also run
in Hatari (1 MB ST, TOS 1.04).

"Stock gcc" is gcc 16.2.0 with two patches that it needs to build for the 68000. "Patched gcc" is a gcc 16.2.0 with 37 patches for
better 68000 code, as of 1 January 2027; the goal is to be within 1% of it. Each % is clang compared with that gcc, and
negative means that clang is smaller or faster.

| | clang | patched gcc | | stock gcc | |
|---|---|---|---|---|---|
| Phoenix, code and constants (bytes) | 68168 | 72696 | -6.2% | 76196 | -10.5% |
| Galaga, code and constants (bytes) | 93560 | 98576 | -5.1% | 112768 | -17.0% |
| Phoenix, cycles per frame without key presses | 56922 | 56277 | +1.1% | 56712 | +0.4% |
| Galaga, cycles per frame without key presses | 114657 | 113802 | +0.8% | 121897 | -5.9% |
| Phoenix, cycles per frame, 1500 frames with key presses | 88967 | 85813 | +3.7% | 88457 | +0.6% |
| Galaga, cycles per frame, 1500 frames with key presses | 165587 | 158967 | +4.2% | 172134 | -3.8% |
| Phoenix, cycles per frame, 8000 frames with key presses | 75057 | 72629 | +3.3% | 74209 | +1.1% |
| Galaga, cycles per frame, 8000 frames with key presses | 141999 | 139637 | +1.7% | 149897 | -5.3% |
| Doom for the ST, 128 pictures, million cycles | 333.4 | 326.3 | +2.2% | 393.3 | -15.2% |
| CoreMark, 10 iterations, million cycles | 29.9 | 27.4 | +9.1% | 32.6 | -8.4% |
| zlib, compress, million cycles | 183.0 | 179.1 | +2.2% | 229.5 | -20.2% |
| zlib, uncompress, million cycles | 20.8 | 18.7 | +11.3% | 21.4 | -2.8% |
| zlib, CRC-32, million cycles | 7.5 | 6.3 | +19.0% | 9.3 | -18.9% |

Cycles include the assembly code, which is the same in both builds. The rows without
key presses leave out the first 150 frames. Loops use `dbra`, `(a0)+` and `-(a0)`
where possible. Doom, CoreMark and zlib are C only, at -O2 with the library of each compiler. Before
patch 0039 this table used the old instruction times and an older build of the patched gcc.

At -O1 and -O2 this clang inlines less than on other targets, and unrolls loops only
if the code hardly grows. `-O3`, or `inline` on a function, gives speed priority.
`-mllvm -inline-threshold=225` restores the usual limit. The games are not part of
this repository.

Code size of the 1589 programs of GCC's test suite (see below) that both compilers
accept, for the 68000, compared with the patched gcc:

| Size with gcc | -O2, clang compared with gcc |
|---|---|
| under 100 bytes | -1.7% |
| 100 to 299 | -3.8% |
| 300 to 999 | -15.5% |
| 1000 and more | -14.8% |
| All together | -11.9% |

At -Os clang is 7.2% smaller in total. It pushes the arguments of calls like gcc, or
reserves space for them in the prologue where that is estimated to be faster, for example
for calls in loops.

## Fixes

| Patch | Problem in 23.1.8 |
|---|---|
| 0001 | Backport of upstream 5ed74925eb (MOVEM and PHI lowering) |
| 0002 | `v[i]` on a local array could always access `v[0]` |
| 0003 | A register copy could overwrite the condition codes before a branch, breaking loops |
| 0004 | `divs.l`/`divu.l` in object files overwrote `%d0` with the remainder |
| 0005 | `btst` could test the wrong bit |
| 0006 | `va_arg` of a struct read a pointer instead of the struct |
| 0007 | Stack offsets beyond 16 bits were silently truncated; now an error |
| 0008 | Loads that extend read too much memory; wrong zero extension in address registers; `va_arg` of `double`; `float` and `double` results of library functions; instructions that a 68000 does not have; `move` from `%sr`, which is privileged on later CPUs |
| 0009 | Calls and structure layout did not match gcc, and returning a struct could overwrite the caller's variables; size and speed of the code |
| 0010 | Larger code than gcc; the disassembler could read behind the end of a section |
| 0011 | Loops without `dbra` and auto-increment addressing; slow shifts by 9 to 15 bits on the 68000 |
| 0012 | Values in the wrong stack slots when several registers are saved with one `movem`; wrong results of some comparisons (`cmp` followed by `subx` or `addx`); `__builtin_mul_overflow` missed overflows and used `mulu.l` on a 68000; arguments without a size or with an alignment above 4; crashes with stack frames over 32 KB, vector comparisons, `__builtin_return_address` and `__builtin_frame_address` |
| 0013 | Inline assembly and `.s` files: only some instructions were known, and some gave wrong code without a message (everything after a `;` was dropped, `move.w #x,%sr` changed `%d0`, 16-bit index registers were used as 32-bit ones); `cmpi` with an operand relative to PC on the 68000 in the small code model; 32-bit displacements relative to PC in assembly for the 68020 |
| 0014 | `__builtin_setjmp` and `__builtin_longjmp` were missing; the compiler stopped with "Cannot select" at a store like `array[2] = x` to a global array in the small code model, which is the default, and sometimes with `-fPIC` |
| 0015 | Slow and large copies: `memcpy` and `memset` of a constant size use `move.l (a0)+,(a1)+` or a `dbra` loop up to 256 bytes (32 at an unknown address on the 68000); shorter code for words and longs at odd addresses, for a long put together from four bytes, and for `__builtin_bswap32`; the 68020 accesses unaligned data directly |
| 0016 | `-g` with optimization stopped the compiler; debug and unwind information changed the code; C++ exceptions crashed the program and debuggers saw wrong call stacks, because the unwind information had negative offsets, no saved registers and the wrong return address |
| 0017 | Arguments were never pushed, so small functions were larger than with gcc, and stack space was reserved even on a path without a call; the stack was assumed to be aligned to 8 bytes, which gcc does not guarantee |
| 0018 | From LLVM's list of issues: wrong bytes in some vector comparisons ([#244587](https://github.com/llvm/llvm-project/issues/244587)); the assembler did not stop at `.p2align` after data with an odd size ([#205842](https://github.com/llvm/llvm-project/issues/205842)); `llvm-dwarfdump` did not know the M68k relocations |
| 0019 | "branch target out of range" in functions over 32 KB on the 68000, which has no long branches; they use `jmp` now. The same for `dbra` on all CPUs |
| 0020 | **Wrong results:** a function could overwrite its result in `%d0` with a constant that it used afterwards, or change an address that it returned in `%a0`. Possible since 0009 and more likely since 0017, so compile again what those versions built |
| 0021 | The full address of a global was repeated in every instruction; now it is loaded once into a free register, also for hardware registers |
| 0022 | Constant addresses such as `$ffff8240` always took 4 bytes; now 2 if they fit, as with GNU as. The disassembler did not know this form |
| 0023 | Slow loops that count down but are continued or left in the middle; the condition codes were saved, and registers copied through the stack, where the comparison can be done later |
| 0024 | Interrupt handlers (`__attribute__((interrupt))`) changed `%d0`, `%d1`, `%a0` and `%a1`, and returned with `rts` if they ended with a call; gcc's name `interrupt_handler` was ignored. A function with an aligned and a variable-length array changed its caller's `%a4` |
| 0025 | Shared libraries and position-independent programs with C++ exceptions needed text relocations. Backport of [#235347](https://github.com/llvm/llvm-project/pull/235347) |
| 0026 | Wrong addresses if a 16-bit value was combined with a high word, for example in the index of an array with elements of 73728 bytes. A bug in 0010; Phoenix crashed when the mothership appeared |
| 0027 | Found with GCC's tests. Wrong results: aligning the stack overwrote an argument in `%d0` in a `static` function with an aligned local variable; a 32-bit division (68020 and later) was moved in front of the check for zero. Crashes: some selections between two vectors, and some multiplications with a negative constant |
| 0028 | Inline assembly as with gcc: `long long` and `double` in two consecutive registers (`%0` and `%R0`), `float` in a register, the constraints `p` and `Q` for all addresses. Global variables in a register, such as `register int x __asm__("%a4")` |
| 0029 | The FPU was never used for calculations, only to return results: now arithmetic, comparisons, conversions, square roots, constants and copies use it, `%fp2` to `%fp7` are kept in calls, and interrupt handlers save its registers. Inline assembly with the constraint `f` and `%fp0` to `%fp7`; all instructions of the 68881 and of the FPU of the 68040 in the assembler; `-m68882` |
| 0030 | Six bugs on all CPUs, the 68000 too, found with random programs. Wrong results: a constant for the low byte or word of a register cleared the rest of it, as in `x << 10 \| (unsigned char)(1 << n)`; a register whose upper byte was still needed was used for a 16-bit calculation; the upper word was lost if a word was copied between a comparison and its use; `subx.l` with an address register; and in functions with more than 32 KB of local variables a copy could overwrite the result of a comparison. A crash at -O0 with 64-bit arithmetic |
| 0031 | ColdFire: all CPUs of gcc, without the FPU. The assembler rejects what such a CPU does not have. The long multiplications and divisions with two registers (`mulu.l %d1,%d2:%d3`) or a memory operand, also for the 68020 and later |
| 0032 | **Wrong results** on all CPUs: `asm` statements change the condition codes, as in gcc, but the compiler used a comparison from before the statement after it. "cc" in the list of clobbers was ignored. Doom for the ST drew wrong pictures |
| 0033 | Slow code on the 68000: every long multiplication called the library, constant shifts were never replaced by `swap` or `add.l`, spilled values were always loaded first, registers were cleared twice, and instructions were ordered for a pipeline that these CPUs do not have. Faster division in the library. Also a possible crash with arguments over 30000 bytes, "Incomplete scavenging after 2nd pass", which was seen only with these changes |
| 0034 | Slow `switch`: jump tables had 32-bit addresses; now 16-bit offsets behind the jump, as with gcc. Values were loaded before a comparison instead of compared in memory. The assembler cut off a difference of two labels that does not fit in `.short`, without a message |
| 0035 | Wrong results, since patch 0033 (commit `fe7d478`): when a 16-bit variable on the stack was extended to 32 bits in an address register, the compiler wrote `ext.l %a5`, which does not exist, and the CPU executed `ext.l %d5`. Found on the 68000 and on the 68020 to 68060; ColdFire is not affected. **Update and recompile if you used `fe7d478`.** The compiler now stops with an error if an instruction gets the wrong kind of register. Also, a register could be marked as free while it was still needed, after a comparison was moved; no program with wrong results is known |
| 0036 | Loops that contain other loops calculated addresses such as `a[i]` again with an index each time; now they step a pointer. Setting a bit-field read and wrote the whole long instead of one byte or word. At -Os long multiplications on the 68000 were not calls of the library, which made programs larger since patch 0033 |
| 0037 | Slow loops with two exits, such as `memchr` and `strcmp`: now `cmp.b (a1)+,d1` and a correction where the pointer is still needed. In large functions a value was loaded and stored with two instructions instead of `move.b (a1,d1),(8,a0)`. A rare `if` with several assignments was replaced by selects, which are slow because these CPUs have no conditional move |
| 0038 | Slow multiplications by constants on the 68000 and 68010: now the fastest mix of shifts and additions, or `mulu` or `muls`, by their cycles; `x*160` takes 32 in place of 44. Loops such as `while ((*d++ = *s++))` copy with `move.b (a0)+,(a1)+` |
| 0039 | An unneeded register when a value becomes wider: `n * 40` with an 8-bit `n` and a 16-bit result saved and restored `%d2`, about 28 cycles on the 68000 |
| 0040 | Slow loop ends: `dbcc` with a condition (`dbeq`, `dbls` ...) was never used, and `dbra` only for counters that fit in 16 bits. Words that a loop loads with zeros above them were cleared again in every pass. The branch distance of `dbeq` and the others was not checked in assembly |
| 0041 | A `switch` with the cases 1, 2, 3 ... and results in a straight line subtracted 1 from the index and added an offset to the result, also where the `default` result made both unnecessary |
| 0042 | Loops that end with a condition had one `bra` too many in each pass, because their end was put at the top. Loops such as `while (n-- != 0)` compared with -1. `x = s->n++` needed four instructions instead of a load and `addq.l #1,(4,a0)`. `and.l #255` after loading a byte with an index |
| 0043 | `-fno-integrated-as`: constant addresses such as `$ffff8260` became undefined symbols in GNU as, now `0xffff8260`; GNU as was not told the CPU. `__REGISTER_PREFIX__` was empty, now `%` as with gcc. Found with Linux for the ST |

They come with regression tests, except 0001 and 0007. None of 0002 to 0024, 0026 to 0043 has
been submitted upstream. [LLVM_READ_THIS.md](LLVM_READ_THIS.md) is a summary for the LLVM developers: 16 of 17 bugs that
were tried are still in LLVM's main branch of 1 January 2027.

## Test results

- LLVM's M68k code generation, assembler and disassembler tests: 258 of 258 pass, and two tests of the optimizer. The expected
  output of most of them was regenerated, because the code and the comment character
  are different now.
- `tests/run.sh`, compared with gcc under qemu at -O0, -O1, -O2, -Os and -O2 -g for
  68020 and 68040, and three programs for all CPUs from 68000 to 68060: 380 of 380 pass. One of them
  tests C++ exceptions.
- `-g` does not change the code: checked with both games and the GCC programs below,
  except `memclr` and `memcpy-a1` to `-a8`. The only difference is in `builtin-prefetch-2`, an unused stack frame.
- Assembler: 1950 instructions of the 68000 that GNU as accepts, in all sizes and
  addressing modes. All but two are accepted, `sub.b` and `subq.b` with an address
  register, which do not exist. The bytes are the same, or a longer form of the same
  instruction. For 2912 more with absolute addresses the bytes are the same as well.
  GNU as accepts the `-S` output of the GCC programs below for the 68000
  in the small and in the large code model.
- `tests/m68000/abi.sh`, calls between files from gcc and clang, branches over more
  than 32 KB, accesses to globals, loops, combined words, shifts, division, jump tables, bit-fields, searches, multiplications and interrupt handlers on the 68000: 76 of 76 pass.
- Software floating point against a PC, `tests/softfloat.sh`, on a 68000 and a 68020: 8 of 8 pass.
- The FPU, `tests/fpu.sh`, on a 68020, 68030, 68040 and 68060: every kind of operation with random numbers
  against a PC, and calls between files from gcc and clang: 64 of 64 pass. `tests/fpu-random.py` makes random
  programs and compares them with the PC: no difference in 250 programs.
- Assembler: 2165 lines with instructions of the 68881, and 740 for the 68040, in all sizes and addressing
  modes, give the same bytes as GNU as.
- GCC's `gcc.c-torture/execute` (1702 programs), `tests/torture.sh` on a 68020 and
  `tests/m68000/torture.sh` on an emulated 68000:

| | 68000 -O0 | 68000 -O2 | 68020 -O0 | 68020 -O2 |
|---|---|---|---|---|
| Pass | 1550 | 1553 | 1617 | 1601 |
| Rejected by clang, mostly GCC-only extensions | 51 | 52 | 52 | 52 |
| Skipped, also fails with gcc here | 84 | 85 | 23 | 34 |
| Compiler error or crash | 0 | 0 | 0 | 0 |
| Runs but gives a wrong result, or takes too long | 13 | 11 | 9 | 15 |
| Does not link | 4 | 1 | 1 | 0 |

These runs use the large code model. In the small one, the default, the 68000 gives the
same results, except for programs that are too large for it: it reaches 32 KB.

None of the remaining wrong results is a known M68k bug. Most of these programs also
fail with clang on x86-64, because they need flags such as `-fwrapv` that the scripts
do not pass, or rely on GCC-specific behaviour. `20010122-1` needs a frame pointer in
the caller. `pr64242` compares a new `alloca` with a pointer from memory, and LLVM
assumes that these are never equal. `920501-6`, `memcpy-2`, `strcpy-1` and `pr23135` pass on the 68000 with a
higher cycle limit. `printf-chk-1`, `vprintf-chk-1` and the programs that do not link
were not investigated. The rejections include some of `memclr` and
`memcpy-a1` to `-a8`, which took longer than the 20-second limit on a busy machine.
With a limit of 200 seconds they pass on both CPUs at -O0 and -O2.

GCC's other tests (`gcc.target/m68k`, `c-torture/compile`, `gcc.dg/torture` and `g++.dg/torture`) were
run for all CPUs from 68000 to 68060 at -O0 and -O2: 4793 files compiled, and 1325 programs run in qemu. What
still fails is listed in [HANDOVER.md](HANDOVER.md). GNU as, limited to one CPU at a time, accepts the output of a sixth
of the GCC programs at -O2 and -Os for each CPU.

`tests/random-int.py` makes random programs with 8 to 64-bit arithmetic and compares them with the compiler of the
PC. It also checks the code with LLVM's verifier, which finds mistakes that do not change the result of the program.
It found the bugs of patches 0030 and 0035. With patch 0043, 4400 programs for the 68000, 68020, 68040 and three
ColdFire CPUs at -O0 to -O3 and -Os give no difference.

ColdFire was tested with qemu, against gcc:

- The same GCC programs with `tests/coldfire/torture.sh` for a 5206 at -O0, -O1, -O2 and -O3, a 5208 at -Os and a
  5475 at -O0 and -O2: 1557 of 1702 pass on the 5206 at -O2, and every failure is one that the 68000 has too, or
  comes from a compiler flag that the test needs. GNU as accepts the output of all of them for the CPU.
- `c-torture/compile` and the other suites for the 5206 and 5475: the same files compile as for the 68000.
- Size at -Os for the 5206, 1589 of the GCC programs (without `memclr` and `memcpy-a*`): 6.6% smaller than with gcc.

The 68000 tests need an emulator built from `tests/m68000/run68000.c` and
[Musashi](https://github.com/kstenerud/Musashi), and a gcc that supports `-m68000`:
see [HANDOVER.md](HANDOVER.md), which also explains how to change the compiler and
what is planned.

Linux 7.3.5 for the Atari ST ([stlx](https://github.com/udoschneider/stlx)) on the 68000, built with clang, GNU as and ld: it boots in
Hatari, and the kernel's own tests give the same results as with the patched gcc. This needed the three
fixes of patch 0043. The code at -Os is 21.8% larger than gcc's, at -O2 7.1% to 8.1% smaller.

## Software floating point on the 68000

The library gives the same bits as the hardware of a PC, also for infinity, NaN and denormals
(`tests/softfloat.sh`). Cycles for one operation, with about 145 for the loop around it:

| | clang | gcc 16.2 |
|---|---|---|
| `double` addition | 1034 | 1450 |
| `double` multiplication | 2198 | 6460 |
| `double` division | 3284 | 4520 |
| `float` addition | 904 | 1102 |
| `float` multiplication | 1198 | 2286 |
| `float` division | 1468 | 2170 |

## Known problems

- ColdFire: the FPU of the 5470 to 5485 is not used, and the MAC units only with a separate file for GNU as.
- The CPU32 (68332 and others) and the Fido are not supported.
- GNU as does not accept the `-S` output of `-fPIC`: it does not know `@GOTPCREL`. Compile to an object file.
- `long double` is the same as `double`. In gcc it has 12 bytes, so do not use it
  in calls between the two.
- A struct with a bit-field that is exactly as wide as a machine type and already
  aligned can have alignment 1 instead of gcc's 2. Its size and contents match.
- Interrupt handlers save the registers of the FPU if they need them, but not its internal state. Add `fsave` and
  `frestore` if a handler that uses the FPU can interrupt one of its instructions.
- On a 68020 or 68030 results can differ in the last bit from other processors, because the FPU calculates with
  80 bits. gcc does the same, but rounds at every assignment with `-std=c99`; clang does not.
- `trunc` and conversions to integers can set the "inexact" flag of the FPU.
- Without optimization, a signaling NaN of type `double` can become a quiet one when it is only looked at, because
  it is loaded into a register of the FPU.
- `__fp16` calls `__extendhfsf2`, `__truncsfhf2` and `__truncdfhf2`, which libgcc does not have for the 680x0:
  build them from `llvm-project/compiler-rt/lib/builtins`. `_Float16` is not supported.
- The assembler covers the 68000 and the FPU, without packed decimal numbers (`.p`) and with constants only as
  integers or as the bits in hexadecimal (`#0x3f800000`). Of the additions in later CPUs it
  only knows what the compiler uses. For other instructions use a separate file for
  GNU as, or `-fno-integrated-as`.
- `-fno-integrated-as`: all branches have at least 4 bytes, because GNU as shortens only `jeq`, `jra` and so on. This makes the
  code of Linux 6% larger. Clang's own assembler does not have this problem.
- With `-fPIC` or `-fPIE` on the 68000, a branch over more than 32 KB is rejected with
  "branch target out of range", because `jmp` needs a fixed address. `bra.w` and other
  branches with an explicit size in assembly are never made longer.
- Inline assembly: operands of more than 64 bits cannot be in registers.
- A global variable in a register (`register int x __asm__("%a4")`) can use `%d2` to `%d7` and `%a2` to `%a6`, and
  has at most 32 bits. As with gcc, all files that are called between its uses must keep the register. `%a4`
  and `%a6` are not possible in functions that need them for the stack frame; the compiler reports that.
- `__builtin_clear_padding` on a C++ object with a virtual base class damages the object. This is
  a bug of clang 23 on other processors too.
- For the 68000 and 68010 use a C library built for them. One for the 68020 returns `float` and
  `double` in `%fp0`, so `sqrt` and others give wrong results.
- Software floating point always rounds to nearest; `fesetround` has no effect on it.
- Nothing was run on real hardware.

## Licence

The patches modify LLVM and are under the same licence, Apache 2.0 with LLVM
Exceptions; see `LICENSE.txt`. The scripts, tests and the runtime library here use it too. Programs
that you compile, and that contain the runtime library, do not have to be under this licence.
