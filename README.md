# clang for the Motorola 68000 family

Scripts and patches to build clang 23.1.8 with LLVM's experimental M68k backend,
including fixes for several bugs that made the stock release generate wrong code.

**Status: experimental.** Ordinary integer C and simple C++ work on 68020/68040
Linux in our tests. Read [Known problems](#known-problems) before relying on it.

## Build

Needs git, cmake, ninja, gcc/g++, mold, ccache, about 11 GB of disk, and the GNU
m68k cross tools (LLVM's linker does not support M68k). On Debian/Ubuntu:

    sudo apt install git cmake ninja-build g++ mold ccache g++-m68k-linux-gnu qemu-user
    ./build.sh            # JOBS=4 ./build.sh to use fewer cores

This clones LLVM, applies `patches/`, and installs into `./install`. The first
build took about an hour with 10 jobs on a 12-thread machine.

## Use

    install/bin/clang -mcpu=68020 -O2 -fno-pic -Xclang -mcmodel=large -c hello.c
    m68k-linux-gnu-gcc -static hello.o install/lib/m68k/libclang_softfp.a -o hello
    qemu-m68k ./hello

- `-fno-pic -Xclang -mcmodel=large`: the default code model reaches data with
  16-bit offsets, which overflow in anything as big as a static glibc program.
- `libclang_softfp.a`: clang expects floating-point helpers to return results in
  `%d0/%d1`, while the Linux libgcc returns some of them in `%fp0`. Link this
  archive if the program uses `float` or `double`.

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

0002 to 0006 come with regression tests. None of 0002 to 0007 has been submitted
upstream.

## Test results

- LLVM's M68k tests: 178 of 178 pass. The expected output of three of them was
  regenerated for these fixes.
- `tests/run.sh`, compared with gcc under qemu at -O0, -O1, -O2 and -Os for 68020
  and 68040: 24 of 24 pass.
- GCC's `gcc.c-torture/execute` (1702 programs, 68020, `tests/torture.sh`):

| | -O0 | -O2 |
|---|---|---|
| Pass | 1579 | 1560 |
| Rejected by clang, mostly GCC-only extensions | 58 | 62 |
| Skipped, also fails with gcc here | 23 | 34 |
| Compiler error or crash | 16 | 12 |
| Runs but gives a wrong result | 25 | 34 |
| Does not link | 1 | 0 |

Not every wrong result is a compiler bug: some programs need flags such as
`-fwrapv` that the script does not pass, or rely on GCC-specific behaviour. The
rest have not all been investigated.

## Known problems

- **Library functions returning `float` or `double` give wrong results**
  (`sqrt`, `floor`, `pow`, ...). glibc returns them in `%fp0`; clang reads
  `%d0/%d1`. There is no warning. The compiler does not use the FPU.
- Functions with more than about 32 KB of local variables do not compile.
- `__builtin_return_address` and some vector code crash the compiler.
- 68000 and 68010 code generation is covered only by LLVM's own tests here;
  nothing was run on those CPUs or on real hardware.

## Licence

The patches modify LLVM and are under the same licence, Apache 2.0 with LLVM
Exceptions; see `LICENSE.txt`. The scripts and tests here use it too.
