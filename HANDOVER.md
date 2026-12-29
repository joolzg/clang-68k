# Handover

For whoever continues this work. [README.md](README.md) tells how to build and use the
compiler, what each patch fixes, all test results and the known problems. This file
has the rest: how to change the compiler, how to check a change, and what is next.

State of 30 December 2026: patches 0001 to 0016 for LLVM 23.1.8, all tests in the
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

After a change, `ninja -C build clang llc opt` is enough for the tests below. `./build.sh`
installs.

## Where things are

All paths are in `llvm-project/llvm/lib/Target/M68k`.

| File | What it does |
|---|---|
| `M68kISelLowering.cpp` | Calls, arguments, comparisons, `setjmp`, most lowering |
| `M68kSelectionDAGInfo.cpp` | `memcpy` and `memset` of a constant size |
| `M68kLoopCounter.cpp` | New. Before instruction selection: counts loops down, for `dbra` |
| `M68kCCRCopies.cpp` | New. Tests a value again instead of saving the condition codes |
| `M68kAutoIncrement.cpp` | New. `(a0)+` and `-(a0)`, after register allocation; `M68kPointerSteps` prepares it |
| `M68kPeephole.cpp` | New. Last pass: shorter instructions, `dbra`, saving registers with `-(sp)` |
| `M68kFrameLowering.cpp` | Stack frames, saved registers, unwind information |
| `AsmParser/`, `Disassembler/` | Inline assembly, `.s` files, disassembly |

The ABI in clang is in `clang/lib/CodeGen/Targets/M68k.cpp`. The routines that compiled
code calls are in `runtime/`, and `build-runtime.sh` builds them.

## Checking a change

Every patch so far passed all of these. Set `BIN=build/bin` to test a compiler that is
not installed.

| Check | Command | Expected |
|---|---|---|
| LLVM tests | `build/bin/llvm-lit llvm-project/llvm/test/{CodeGen,MC,MC/Disassembler}/M68k` | 200 pass |
| clang tests | the `RUN:` lines in `clang/test/CodeGen/M68k` | all pass |
| Programs, 68020 and 68040 | `tests/run.sh` | 120 pass |
| Calls between gcc and clang | `tests/m68000/abi.sh` | 8 pass |
| GCC's test suite, 68000 | `tests/m68000/torture.sh <dir> <results> -O0 -O2` | the table in the README |
| GCC's test suite, 68020 | `tests/torture.sh <dir> <results> -O0 -O2` | the table in the README |
| Same code with and without `-g` | compile the suite twice and compare | only `builtin-prefetch-2` differs |
| Games | `bench/`, see below | same state as gcc |

`<dir>` is `gcc/testsuite/gcc.c-torture/execute` of the GCC sources. Keep the results of
an accepted run and compare the next one with them. Compare which programs fail, not only
how many.

If the expected output of LLVM tests changes, regenerate it with
`utils/update_llc_test_checks.py` and read the difference. A new test should fail with the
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
memory of two builds. The numbers in the README belong to one version of the game sources.
Newer sources give other numbers, with the same compiler too.

## Things that are easy to get wrong

- **Code model.** The default is the small one, with 16-bit offsets. Nearly all tests use
  `-fno-pic -Xclang -mcmodel=large`. Test the small one as well (`MODEL=-fno-pic` for
  `tests/m68000/torture.sh`); it had its own bugs.
- **Condition codes.** `move` changes them on this CPU. Anything that inserts, moves or
  removes a register copy must check whether CCR is live. Several bugs were of this kind.
- **Debug instructions.** Passes must skip them, or `-g` changes the code or crashes.
- **Time limits.** The torture scripts stop a compilation after 20 seconds. On a busy
  machine `memclr`, `memcpy-a1`, `-a2`, `-a4` and `-a8` at -O2 exceed that and appear as
  rejected. Run them alone with a longer limit before looking for a bug.
- **Cycle limit.** `920501-6` always exceeds it on the 68000. That is not a failure.
- **Disassembly.** A 68000 listing needs `objdump -m m68k:68000`.

## What is next

1. **Arguments of calls.** The main reason why small functions are 11.6% larger than with
   gcc. clang reserves the space for arguments in the prologue and stores into it. gcc uses
   `move.l x,-(sp)`, and nothing at all on a path without a call. A `lea (-n,sp),sp` after
   calls that never return is also useless. Start at `LowerCall` in `M68kISelLowering.cpp`
   and `hasReservedCallFrame` in `M68kFrameLowering.cpp`. Unwind information must stay right
   when the stack pointer moves in the middle of a function: `tests/unwind.cpp` checks that.
2. **Copies between global variables.** Small ones use `move.l abs,abs` with 10 bytes
   each. Address registers would be shorter.
3. **`long double`** has 8 bytes instead of gcc's 12.
4. **`dbra`** for loops that test the counter somewhere else than at the end.
5. **Not investigated:** `printf-chk-1`, `vprintf-chk-1`, and the few programs of the GCC suite
   that do not link.
6. **Not done at all:** a run on real hardware, and sending the patches upstream.
