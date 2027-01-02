# Handover

For whoever continues this work. [README.md](README.md) tells how to build and use the
compiler, what each patch fixes, all test results and the known problems. This file
has the rest: how to change the compiler, how to check a change, and what is next.

State of 2 January 2027: patches 0001 to 0042 for LLVM 23.1.8, all tests in the
README pass or are explained there, and nothing is half finished.

## Goal

A good C compiler for the 68000 (Atari ST, Amiga), as close to gcc as possible in size
and speed. General compiler work comes first: wrong code, crashes, missing features,
then size and speed. The two games are a benchmark, not something to tune for.

**Speed target: within 1% of the patched gcc** (the one in `GCC68K`, not stock 16.2.0), with each program in the README's table.
On 1 January 2027 the slowest ones were zlib (+12.9%) and CoreMark (+11.1%), then Galaga (+4.9% when played), Phoenix
(+3.8%) and Doom (+2.6%). Patch 0040 brings zlib to +3.7% for compression, and CoreMark to +9.6%, Galaga to +4.7% and Doom to +2.4%. That gcc is rebuilt often: measure it again before each comparison, and never compare with
saved numbers.

## How the repository works

Every new file in `runtime/`, `tests/` and `bench/`, and every script, starts with the line
`SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception` in a comment, behind `#!`.

LLVM itself is not in the repository. `build.sh` clones it into `llvm-project/`, applies
`patches/` in order and builds. `llvm-project/.git/m68k-patches-applied` lists the
patches that a checkout has.

- In a working checkout all patches are uncommitted changes to the LLVM release. So
  `git diff` in `llvm-project` shows everything together, not the latest work.
- Published patches do not change. New work becomes the next number. `build.sh` only adds
  patches that a checkout does not have, so an edited old one would not reach users.
- To make patch 00NN: apply all earlier patches to a clean index, commit that as a tree,
  add the working copy, and run `git format-patch` between the two. Then check that
  the whole series gives the working copy, and add the new name to the list of applied patches.
  Otherwise `build.sh` tries to apply it again.

After a change, `ninja -C build clang llc opt llvm-mc llvm-objdump` is enough for the tests below. `./build.sh`
installs.

## Where things are

All paths are in `llvm-project/llvm/lib/Target/M68k`.

| File | What it does |
|---|---|
| `M68kISelLowering.cpp` | Calls, arguments, comparisons, `setjmp`, most lowering |
| `M68kInstrFPU.td` | New. Everything of the FPU except the instructions between two registers |
| `M68kSelectionDAGInfo.cpp` | `memcpy` and `memset` of a constant size |
| `M68kLoopCounter.cpp` | New. Before instruction selection: counts loops down, for `dbra` |
| `M68kNarrowMultiply.cpp` | New. Before instruction selection: 16-bit multiplications if nothing uses the upper half |
| `M68kExpandPseudo.cpp` | Shifts by a constant, additions with carry and others that become several instructions |
| `M68kCCRCopies.cpp` | New. Tests a value again instead of saving the condition codes |
| `M68kPushArguments.cpp` | New. Before register allocation: pushes the arguments of calls, or leaves them in reserved space |
| `M68kAutoIncrement.cpp` | New. `(a0)+` and `-(a0)`, after register allocation; `M68kPointerSteps` prepares it |
| `M68kGlobalAddress.cpp` | New. After register allocation: loads the address of a global once for several accesses |
| `M68kPeephole.cpp` | New. Last pass: shorter instructions, `dbra`, saving registers with `-(sp)`, reusing the space of arguments, and the unwind information for pushes |
| `M68kFrameLowering.cpp` | Stack frames, saved registers, unwind information |
| `MCTargetDesc/M68kAsmBackend.cpp` | Sizes of branches; `jmp` for long ones on the 68000 |
| `AsmParser/`, `Disassembler/` | Inline assembly, `.s` files, disassembly |

The ABI in clang is in `clang/lib/CodeGen/Targets/M68k.cpp`. The routines that compiled
code calls are in `runtime/`, and `build-runtime.sh` builds them.

## Checking a change

Every patch so far passed all of these. Set `BIN=build/bin` to test a compiler that is
not installed.

| Check | Command | Expected |
|---|---|---|
| LLVM tests | `build/bin/llvm-lit llvm-project/llvm/test/{CodeGen,MC,MC/Disassembler,Transforms/SimplifyCFG}/M68k` | 254 pass |
| clang tests | the `RUN:` lines in `clang/test/CodeGen/M68k` | all pass |
| Programs, 68020 and 68040; `guarded.c`, `asmregs.c` and `globalregs.c` on all CPUs | `tests/run.sh` | 360 pass |
| Calls between gcc and clang, long branches, globals, loops, interrupts | `tests/m68000/abi.sh` | 76 pass |
| Software floating point, compared with the PC | `tests/softfloat.sh` | 8 pass; after a change of `runtime/float68000.S` or `double68000.S` with 3000000 rounds |
| The FPU, compared with the PC and with gcc | `tests/fpu.sh` | 64 pass |
| Random programs with floating point and conditions | `tests/fpu-random.py 1 100` | 0 failures |
| GCC's test suite, 68000 | `tests/m68000/torture.sh <dir> <results> -O0 -O2` | the table in the README |
| GCC's test suite, 68020; `CPU=68040` for another | `tests/torture.sh <dir> <results> -O0 -O2` | the table in the README |
| GCC's test suite, ColdFire | `tests/coldfire/torture.sh <dir> <results> 5206 -O2`, also 5208 and 5475 | 1557 pass, the others see README |
| Random programs with integers, all CPUs | `RT=<folder of the runtime libraries> tests/random-int.py 1 500`; other numbers give other programs. A bug may need thousands | 0 failures |
| Same code with and without `-g` | compile the suite twice and compare | only `builtin-prefetch-2` differs |
| Games | `bench/`, see below | same state as gcc |

`<dir>` is `gcc/testsuite/gcc.c-torture/execute` of the GCC sources. Keep the results of
an accepted run and compare the next one with them. Compare which programs fail, not only
how many.

If the expected output of LLVM tests changes, regenerate it with
`utils/update_llc_test_checks.py` and read the difference. Regenerated output can contain a
bug: two tests had the wrong code that patch 0020 fixes. A new test should fail with the
previous compiler.

### Emulators

The 68000 tests and the games run on [Musashi](https://github.com/kstenerud/Musashi).
Run `make` there first, to generate `m68kops.c`. Then:

    M=path/to/Musashi
    for p in tests/m68000/run68000 bench/run_game; do
      gcc -O2 -w -I$M -o build/$(basename $p) $p.c \
        $M/{m68kcpu,m68kops,m68kdasm}.c $M/softfloat/softfloat.c -lm
    done

`run68000` stops at odd addresses, illegal instructions and accesses outside memory, so
it finds errors that qemu accepts. The scripts take it from `RUN68000`, a gcc that
supports `-m68000` from `REFGCC`, and qemu from `QEMU`.

### Games

They are not in the repository and must not be added: they contain data of the original
arcade games. `bench/build_game.py` builds one with gcc or clang outside its own folder,
`bench/run_game.c` counts cycles per frame with Musashi (its times for long additions between registers, `muls`, `addq.w` to
an address register and divisions are wrong and must be corrected first), and `bench/compare_state.py` compares the
memory of two builds. Compare at least 8000 frames as well: Phoenix only gets to the mothership after
3000 to 7000, and a crash there (patch 0026) was not seen in 1500 frames for many patches. Run both
games in Hatari too, for 12000 VBLs, and look for "Address Error" in its log. The numbers in the README belong to one version of the game sources.
Newer sources give other numbers, with the same compiler too.

## Things that are easy to get wrong

- **Code model.** The default is the small one, with 16-bit offsets. Nearly all tests use
  `-fno-pic -Xclang -mcmodel=large`. Test the small one as well (`MODEL=-fno-pic` for
  `tests/m68000/torture.sh`); it had its own bugs.
- **Condition codes.** `move` changes them on this CPU. Anything that inserts, moves or
  removes a register copy must check whether CCR is live. Several bugs were of this kind.
- **Address registers.** Writing a word to one changes all 32 bits. An instruction that must keep the
  high word needs a data register. `finalizeLowering` sees to that for `INSERT_SUBREG`.
- **Interrupt handlers.** They preserve all registers, so `%d0`, `%d1`, `%a0` and `%a1` are only free
  there if they are saved. `LiveRegUnits` knows that; code that looks for a free register in
  another way must check it, also in the prologue.
- **Arguments in registers.** `static` functions get arguments in `%d0`, `%d1`, `%a0` and `%a1`. Code in
  the prologue must check that a register is not live into the function before using it.
- **Register pairs.** 64-bit operands of inline assembly are the only use of the classes `DR64` and `AR64`.
  `tryInlineAsm` in `M68kISelDAGToDAG.cpp` makes them, because LLVM would take two unrelated registers.
- **QEMU can be wrong.** QEMU 10.2.1 miscalculates some blocks with `extb.l`, `smi`, `lsr.l` and `cmp.b` on the 68020 and
  later, also in code from gcc. If a result is wrong, try `qemu-m68k -one-insn-per-tb` before you look for a mistake in the
  compiler. `tests/random-int.py` always uses it.
- **Random programs and the verifier.** The bug of patch 0035 was published, because it passed all other tests: only
  1 of 2000 random programs had a wrong result. `tests/random-int.py` therefore compiles with `-verify-machineinstrs`,
  which finds such a mistake in the code itself. Run some thousand programs before every push, with new numbers. To
  look at a report: `clang ... -mllvm -verify-machineinstrs` names the pass, and `-mllvm -print-before=<pass>` shows
  the code. `KEEP` is the folder for the programs.
- **Folding stack slots.** `foldMemoryOperandImpl` replaces an instruction by one with memory. The new one can have
  fewer registers to choose from, mostly no address registers; `IsAllowed` compares the register classes. Three bits
  do not tell `%a5` from `%d5`, so `encodeInstruction` stops if the kind of a register is wrong.
- **Kill flags.** Passes ask LLVM which registers are free, and LLVM trusts `killed` and `dead`. Code that moves an
  instruction, or uses a register again, must clear them, also those of implicit operands.
- **Global register variables.** `isReservedByUser` in `M68kRegisterInfo.cpp` looks for them in the module. Functions
  must not save and restore these registers.
- **ColdFire.** It is a subset of the 68020, but `atLeastM68010()` and `atLeastM68020()` are false for it. Ask for
  `isColdFire()`, `hasMul32()` or `hasDiv32()`. A new instruction that it lacks needs the predicate `IsM680x0`. Code
  that makes an instruction without a pattern (`BuildMI`, `setDesc`) must check the CPU itself; if it does not, the
  compiler stops with "Attempting to emit ... instruction". Bytes and words are legal types there, but
  `LowerNarrow` does their arithmetic with 32 bits.
- **Parts of registers.** LLVM has no name for the upper bits of a register: bits 0 to 7 and 0 to 15 have the same
  lane, and all parts of `%d1` the same register unit. That caused three of the bugs of patch 0030. An instruction that
  writes `%b1` or `%w1` while the rest is needed has the operand `implicit $d1`; keep it when an instruction is
  moved, copied or changed, and never replace such an instruction by one that writes 32 bits. X86 has artificial
  registers for the upper bits; the same for M68k would be the thorough solution.
- **Jump tables.** `BR_JT16` and `BR_JT32` stay one instruction until `emitJumpTable` in `M68kAsmPrinter.cpp`, because
  the table must be near the jump. `isLargeFunction` decides about 32-bit offsets, from an upper limit for the size.
- **Shifts by a constant.** They are expanded in `PreprocessISelDAG`, not in a DAG combine: LLVM's own combines turn
  the rotation back into a shift, and the compiler then never ends. Give every compiler run a `timeout` when you
  change this.
- **No result from a custom lowering.** An empty `SDValue` does not mean "call the library": LLVM then makes its own
  sequence if it can. Use `makeLibCall`, as `LowerMUL32` does at -Os.
- **Loop strength reduction.** `reducesOuterLoops` in `LoopStrengthReduce.cpp` turns it on for outer loops, only for
  M68k; `-mllvm -lsr-outer-loops=false` turns it off. The cost model is made for innermost loops, so check zlib's
  `longest_match` after a change: its counter once cost 5%.
- **Known zeros.** `removeClears` in `M68kPeephole.cpp` follows over all blocks which upper bits are zero. A new
  instruction that writes a part of a register must be right in `getWrittenBits`.
- **`asm` in tests.** An `asm` that reads or writes memory through a pointer needs "memory" in its clobbers, or the
  test fails at -O3 with every compiler.
- **Debug instructions.** Passes must skip them, or `-g` changes the code or crashes.
- **The stack pointer moves.** Between the pushes and the release after a call, offsets from
  `sp` are different. `getSPAdjust` in `M68kInstrInfo.cpp` must know every instruction
  that pushes. A block can begin with arguments on the stack, because LLVM joins the common
  ends of calls. `-mllvm -enable-m68k-argument-pushes=false` turns the pushes off, which helps to
  find out if a problem comes from them.
- **Time limits.** The torture scripts stop a compilation after 20 seconds. On a busy
  machine `memclr`, `memcpy-a1`, `-a2`, `-a4` and `-a8` at -O2 exceed that and appear as
  rejected. Run them alone with a longer limit before looking for a bug.
- **Cycle limit.** `920501-6` always exceeds it on the 68000. That is not a failure.
- **Disassembly.** A 68000 listing needs `objdump -m m68k:68000`.

## What is next

1. **Floating point** works since 31 December 2026, in software and with an FPU. How the FPU is used:
   - `float` and `double` are in `%fp0` to `%fp7` if the CPU has an FPU. A register holds 80 bits, so a spill is
     `fmovem.x` with 12 bytes; it does not change the condition codes either.
   - The 68040 and 68060 round every result (`fsadd`, `fdadd`). The 68881 does not, like gcc; `M68kISD::FEXACT`
     rounds what the library returns.
   - A comparison and its use are glued together, because nearly every instruction of the FPU changes its
     condition codes. The flags of the integer unit can be live at the same time.
   - The 68040 has no `fintrz`: a conversion changes the rounding mode in `%fpcr`. The 68060 has no `fscc`.
   - A `double` that is only copied is moved as two integers, which is faster and keeps signaling NaNs.
   - `AsmParser/M68kEncoder.cpp` encodes the operands that the tables do not have.
   - Could be better: at -Os functions with the FPU are up to a third larger than with gcc, which uses
     `fmovem.x ...,-(%sp)` and `(%sp)` instead of `(0,%sp)`; `%fpcr` is saved for every conversion on the 68040.
   Software floating point:
   - Software floating point is correct: 1.2 million random cases, with infinity, NaN and denormals, give the
     same bits as the PC for all 26 kinds of operation, on the 68000 and 68020 at -O0 and -O2.
   - On the 68000, addition, subtraction, multiplication and division are in assembly since then
     (`runtime/float68000.S`, `runtime/double68000.S`), and faster than gcc's library; the table is in the
     README. Comparisons and conversions still come from compiler-rt. The 68020 library is all compiler-rt.
2. **ColdFire** works since 31 December 2026, without the FPU. The CPUs are in
   `llvm/include/llvm/TargetParser/M68kTargetParser.def` and, with their features, in `M68k.td`. What is left:
   - The FPU of the V4e core (5470 to 5485): registers of 64 bits, no `.x`, `fmovem.d`, fewer addressing modes.
   - `mov3q`, `cmp.b` and `cmp.w`, `bcc.l`, and `move.b`/`move.w` of a constant to `(d16,An)` of ISA_B. The assembler
     knows the last three, the compiler does not use them.
   - The library divides with loops from compiler-rt. Assembly like `runtime/int68000.S` would be faster.
   - The MAC units in the assembler. The CPU32, which is not a ColdFire, is not supported either.
3. **`long double`** has 8 bytes instead of gcc's 12.
4. **Speed of the games.** What is left is spread over many functions. `main` and
   `cpu1_interrupt` in Galaga and `UpdateScreenObjects` in Phoenix differ most from gcc.
   Doom for the ST is a better test of this than the games. 128 pictures take 334.8 million cycles with clang and
   326.3 million with the patched gcc. The harness is in `local/doom/`, which is not in git:
   `all.sh` measures Doom, zlib and CoreMark, `h/prof.py` compares cycles for each function and `h/lines.py` for
   each source line. What costs most compared with gcc, in million cycles (from an older gcc, and the old
   instruction times of the emulator; measure again):
   - `R_RenderPlayerView` with `R_Subsector` 3.2, `V_DrawPatchNotScaled` 1.3 (it reads two values from the stack for
     every column, and uses a jump table where gcc compares), `R_DrawMaskedColumn` 1.0, `R_DrawColumnFlat` 0.7,
     `R_DrawFuzzColumn` 0.6, `memchr` 0.5 (gcc uses `dbeq`), `R_LoadColorMap` 0.4, and the division library about 1.2.
     `R_DrawColumnSprite` is as fast as with gcc for each pixel.
   - **Next step:** `inflate_fast` (10.9% slower than gcc) and `crc32_z` (19%) in zlib, and the matrix functions of CoreMark
     (together 15% slower, 59% of its gap). `longest_match` and `bcmp` are as fast as with gcc since patch 0040. `deflate_slow`
     is 1.8% slower since 0042, and zlib compression 2.2%.
   - `isTakenCondBranchCheap` (`TargetLowering.h`) keeps `MachineBlockPlacement` from putting the end of a loop at its top.
     `useBorrow` in `M68kLoopCounter.cpp` makes `if (n-- != 0)` a counter for DBRA that also keeps its value.
     `changeStepInMemory` and `changeByteMask` in `M68kPeephole.cpp` do `addq` in memory and bytes with an index.
   - Loop strength reduction sometimes calculates the test at the end of a loop from two other variables (`lea`, `cmpa`), although
     the counter is there. Seen with `volatile` stores of the counter; not in C programs so far.
   - `joinLoopExit`, `changeLoopBranch` and `keepZeros` in `M68kPeephole.cpp` make the ends of loops. A loop with only one or two
     passes becomes a little slower with a 32-bit counter (`R_DrawColumnFlat`, 1.7%).
   - Division: the library compares before it uses `divu`. To use `divu` and test for an overflow with `bvs` saves 12
     cycles for each fast division, if an overflow takes about 10 cycles as in the manual. Musashi counts 140 cycles for
     every `divu`, so Doom became slower in it (by 1.2 million) and this was not kept. Measure it in Hatari first.
   - LLVM's optimizer makes selects from branches. `getCmpSelInstrCost` in `M68kTargetTransformInfo.h` tells it that they
     are slow, and `foldTwoEntryPHINode` in `SimplifyCFG.cpp` uses that. This costs Galaga 0.3% and helps the others.
   - Multiplication by a constant: `MulByConstant` in `M68kISelLowering.cpp` searches for the cheapest shifts and additions
     on the 68000 and 68010 and compares them with `mulu`, `muls` (38 + 2n cycles) and the long sequence. The 68020 and
     later still use LLVM's rule with two shifts; they shift by any count in the same time and need their own numbers.
   - A `switch` with the cases 1, 2, 3 ... whose results and `default` are on one line (1 -> 40, 2 -> 80, default 0) uses
     the index directly: `doesDefaultExtendLinearMap` in `SimplifyCFG.cpp`. No benchmark has such a `switch`. Cases that begin
     elsewhere, or a default next to the last case, still get the subtraction.
   - Ideas: a register copy that must keep the flags goes through the stack (`copyPhysReg`), also where the flags come
     from the same value, so that `move.l` would set them again; memory operands for `muls` and `mulu`, the CRC and inflate loops of zlib
     (zlib is 12% to 21% slower than with gcc).
   `settings` in `g_game.c` of this version of Doom needs a starting value (`= { 0 }`): it is used without one, and clang
   then turns the messages off. That is a mistake in Doom, not in the compiler.
5. **Disassembler.** `llvm-objdump` prints `<unknown>` for some instructions that the
   compiler uses, such as `clr`, `tst`, `addq` and `pea` with an absolute address.
   **Planned (68030):** the assembler does not know these instructions, checked for the 68030 on 1 January 2027: `movec`, `moves`, the MMU
   (`pmove`, `pflush`, `pflusha`, `pload`, `ptest`), the bit-field instructions (`bfextu`, `bfins`, `bfffo` ...), `cas2`,
   `chk2`, `cmp2`, `pack`, `unpk`, `trapcc` and the memory indirect addressing modes. `-fno-integrated-as` uses GNU as
   instead. For the 68020 and later the compiler does not use bit-field instructions or scaled indexes (`%d0.l*4`).
6. **Not investigated:** `printf-chk-1`, `vprintf-chk-1`, and the few programs of the GCC suite
   that do not link.
7. **Not done at all:** a run on real hardware, and sending the patches upstream.

- **Linux for the Atari ST as a test** ([stlx](https://github.com/udoschneider/stlx), Linux 7.3.5 on a 68000 without an
  MMU), done on 2 January 2027. Clang builds the whole kernel with GNU `as` and `ld` and patch 0043 (see below), and it boots in Hatari. The kernel's
  own tests (`test` and `test2` of `bench/linux.sh` in gcc-68k) give the same results as with gcc: all 791 of `test2`, and the 232 of `test` that gcc
  reaches before its time limit. The 2 failures (`kunit_platform_device`) are the same. What is left is size and speed, compared with the patched gcc:
  - Code at -Os: 1,383,234 bytes, gcc 1,135,712 (+21.8%). At -O2 clang's is smaller: 2,250,839 against 2,447,935 (-8.1%) for `test2`, 2,399,609
    against 2,582,791 (-7.1%) for `test`.
  - **Short branches, the easiest next step.** GNU `as` makes every `beq`, `bra` ... without a size 4 bytes long; only `jeq`, `jra` ... become
    short. Clang writes `beq`. 41,433 branches of the kernel could be short: 82,866 bytes, 6.0% of its code and 33% of the difference.
    Only `-fno-integrated-as` is affected; clang's own assembler shortens them.
  - Copies of a struct that may have an odd address are split into values and stored byte by byte: 2058 bytes instead of 426 in `cp_statx`
    (SROA makes this from `memcpy`). Divisions of 64 bits by a constant are inline; not measured.
  - The long tests of `test2` take 1.0% more time and those of `test` 18.5%. Most of that is `lib/crc`: `crc64_be` +26.5%, `crc7_be` +23.0%,
    `crc16` +16.5%. gcc clears the register of the index once before the loop (`moveq #0`), clang in every pass. `test_hash_or` +15.4%.
    The checksum tests are 24% to 25% faster than with gcc.
  - Not a bug: `test_rhashtable` prints `max_size 65536` with clang and 8192 with gcc. A `printk` there reads a variable and calls a function
    that changes it, and C does not define the order of arguments.

- **Patch 0043** is finished and passes all checks, but is not in the repository yet. It has the three fixes that Linux
  needed: absolute addresses are written as `0x8260` because GNU `as` takes `$8260` for a symbol, `as` gets the CPU, and
  `__REGISTER_PREFIX__` is `%`.

- **The fixes compared with LLVM's main branch** (`f68abb1b0` of 1 January 2027, built in a separate folder): 17 bugs of
  [LLVM_READ_THIS.md](LLVM_READ_THIS.md) have a small program or machine-code test each. All 17 show up in the unpatched 23.1.8, and 16 in
  main. Main passes only the one for a copy between a comparison and its branch (patch 0003). The vector comparison (#244587) is right there
  at -O2 only. Two points were removed from that text: the crash with `-g` came from our own patch 0003, and the extending loads (patch 0008)
  could not be shown to give wrong code.

### Bugs found, not fixed

**Order of work: bugs that affect the 68000 first, then the other processors.** Find out for every
bug which CPUs it affects. A new bug on the 68000 goes ahead of other work, ColdFire included.
The bugs in this table affect all CPUs.

All were found with GCC's tests on 30 and 31 December 2026. The names are files in GCC's `gcc/testsuite`.

| Test | What happens | Where |
|---|---|---|
| `gcc.c-torture/compile/20000804-1` | "could not allocate output register": a 128-bit operand in four registers | M68k, all CPUs. Rare |
| `gcc.c-torture/compile/pr117358` | "Broken module found" from -O1: a wrong declaration of `snprintf` with `const` | probably clang in general, clang 21 is fine |
| `g++.dg/torture/builtin-clear-padding-5`, `-2` | `__builtin_clear_padding` clears the table pointer of a virtual base class. `-5` crashes in x86-64 code from this clang as well | clang in general |

Not bugs, but easy to take for one:

- A 68000 or 68010 program linked with a C library for the 68020 gets wrong results from functions such as `sqrt`: that
  library returns `float` and `double` in `%fp0`, the 68000 expects them in `%d0`. This is why
  `pr69355` and `pr41094` fail here on those CPUs.
- `fp-uint64-convert-double-1` and `-2`: software floating point always rounds to nearest and ignores
  `fesetround`. GCC runs them only with an FPU.
- `pr126464` fails on the 68040 and 68060 with gcc as well: qemu does not overflow `fdadd` at the range of `double`.
- `c99-contract-1` on a 68020 or 68030 (80 bits, see the README) and `builtin-fp-int-inexact-c23` (gcc has an option for it).
- `builtin-issignaling-1` at -O0 on CPUs with an FPU: a `double` goes through a register of the FPU, which makes a
  signaling NaN quiet.
- `bfloat` with `llrint`, `llround` and strict conversions, and strict arithmetic with `half`, stop llc on every CPU.
  These are gaps in LLVM; clang does not produce them for C.
- `g++.dg/torture/pr120098` needs about 20 seconds in qemu.
- `builtin-math-7`, `pr91155`, `pr85334`, `pr100382`, `inf-compare-3` and `-4`, `pr69776-2`, `pr57359-2`, `pr26763-2`, `pta-ptrarith-3`,
  `setjmp-3` and `-4` also fail with clang on the PC. `pr77745` fails because of clang's rules for type aliasing.

LLVM's issues with the label `backend:m68k` were checked on 30 December 2026. All 40 open ones were
read, about 20 of the 46 closed ones, and the code samples of all 86 were compiled. Only the two in
patch 0018 were still wrong here. #181481, 16-bit GOT offsets that overflow in large shared
libraries, was not tried. The titles of the changes to the backend on LLVM's main branch since July
were read too; of the ones that were tested, only #235347 was missing (patch 0025).
The broken interrupt handlers (patch 0024) are not in that list.

GCC's bug list cannot be read by a program. Its regression tests were used instead: besides
`c-torture/execute` also `gcc.target/m68k`, `c-torture/compile`, `gcc.dg/torture` and `g++.dg/torture`. They
found the bugs of patch 0027, so run them for every patch.


Rebasing onto LLVM's main branch was considered and decided against for now: stay on 23.1.8.
