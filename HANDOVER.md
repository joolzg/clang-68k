# Handover

For whoever continues this work. [README.md](README.md) tells how to build and use the
compiler, what each patch fixes, all test results and the known problems. This file
has the rest: how to change the compiler, how to check a change, and what is next.

State of 31 December 2026: patches 0001 to 0028 for LLVM 23.1.8, all tests in the
README pass or are explained there, and nothing is half finished.

## Goal

A good C compiler for the 68000 (Atari ST, Amiga), as close to gcc as possible in size
and speed. General compiler work comes first: wrong code, crashes, missing features,
then size and speed. The two games are a benchmark, not something to tune for.

## How the repository works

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
| LLVM tests | `build/bin/llvm-lit llvm-project/llvm/test/{CodeGen,MC,MC/Disassembler}/M68k` | 226 pass |
| clang tests | the `RUN:` lines in `clang/test/CodeGen/M68k` | all pass |
| Programs, 68020 and 68040; `guarded.c`, `asmregs.c` and `globalregs.c` on all CPUs | `tests/run.sh` | 270 pass |
| Calls between gcc and clang, long branches, globals, loops, interrupts | `tests/m68000/abi.sh` | 40 pass |
| Software floating point, compared with the PC | `tests/softfloat.sh` | 8 pass; after a change of `runtime/float68000.S` or `double68000.S` with 3000000 rounds |
| The FPU, compared with the PC and with gcc | `tests/fpu.sh` | 64 pass |
| Random programs with floating point and conditions | `tests/fpu-random.py 1 100` | 0 failures |
| GCC's test suite, 68000 | `tests/m68000/torture.sh <dir> <results> -O0 -O2` | the table in the README |
| GCC's test suite, 68020; `CPU=68040` for another | `tests/torture.sh <dir> <results> -O0 -O2` | the table in the README |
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
`bench/run_game.c` counts cycles per frame, and `bench/compare_state.py` compares the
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
- **Global register variables.** `isReservedByUser` in `M68kRegisterInfo.cpp` looks for them in the module. Functions
  must not save and restore these registers.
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
2. **ColdFire.** Not supported at all, in LLVM either. This is the next step.
3. **`long double`** has 8 bytes instead of gcc's 12.
4. **Speed of the games.** What is left is spread over many functions. `main` and
   `cpu1_interrupt` in Galaga and `UpdateScreenObjects` in Phoenix differ most from gcc.
5. **Disassembler.** `llvm-objdump` prints `<unknown>` for some instructions that the
   compiler uses, such as `clr`, `tst`, `addq` and `pea` with an absolute address.
6. **Not investigated:** `printf-chk-1`, `vprintf-chk-1`, and the few programs of the GCC suite
   that do not link.
7. **Not done at all:** a run on real hardware, and sending the patches upstream.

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
