# M68k backend: bug fixes and 68000 code quality, based on LLVM 23.1.8

I have been testing clang on the whole 680x0 family and ColdFire, with the plain 68000 (Atari ST, Amiga) first. The
result is a series of 42 patches (about 13,600 lines added in `llvm/` and `clang/`, plus tests):
https://github.com/joolzg/clang-68k. None of my own fixes has been submitted yet. I would like to know which parts you
want, and in what order.

The patches were written with substantial help from an AI tool (Claude) and are labelled as such.

I ran a small program or machine-code test for 17 of the bugs below with unpatched 23.1.8 and with main
(`f68abb1b0`, 1 January 2027). All 17 show up in 23.1.8 and 16 still do in main. The notes in brackets give the exceptions.

## Wrong code fixed (silent miscompiles)

- Inline `asm` did not clobber the condition codes: `getClobbers()` returns `""`, and `"cc"` was ignored. A comparison
  could be reused after an `asm` that had changed the flags.
- `v[i]` on a local array could always access `v[0]`, because the index register was dropped with a frame-index base.
- A register copy between a compare and its branch could overwrite CCR and break loops. (Main
  passes my test.)
- `divs.l`/`divu.l` in object files always wrote the remainder to `%d0`; the `-S` output looked correct.
- `btst` could test the wrong bit at -O0.
- `ExpandMOVI` used `moveq` for byte and word constants even when the rest of the register was still live.
  (Shown with a MIR test only.)
- `RegisterCoalescer` could join registers although bits 8 to 15 were still needed (generic code).
  (Shown with a MIR test only.)
- Stack realignment used `%d0` as scratch, overwriting a fastcc argument.
- 32-bit divisions could be moved ahead of their check for zero, causing a trap that is not in the source.
- 8- and 16-bit `__builtin_mul_overflow` never reported an overflow.
- Interrupt handlers did not preserve `%d0`, `%d1`, `%a0` and `%a1`, and could return with `rts`.
- Some vector comparisons gave wrong bytes ([#244587](https://github.com/llvm/llvm-project/issues/244587), in
  `DAGCombiner`). (Main passes my test at -O2, but not at -O0 and -O1.)

## Crashes and missing support fixed

- Instructions the 68000 does not have (`bra.l`, `muls.l`, `mulu.l`) were generated for it, and functions over 32 KB
  stopped the compiler.
- Wrong unwind information broke C++ exceptions.
- GNU `as` rejected the compiler's assembly output, because of its `;` comments.
- Stores to global arrays failed with "Cannot select" in the default code model.
- Calls, struct returns and struct layout now match GCC, tested by mixing objects from both compilers.
- Added: FPU code generation (68881/68882, 68040, 68060), ColdFire integer support for all 102 GCC CPU names,
  `__builtin_setjmp`, and far more of the instruction set in the assembler.

## Code quality

- Added: `dbra`/`dbcc` loops, post-increment and pre-decrement addressing, pushed call arguments, 16-bit jump tables,
  cheaper constant multiplications and shifts, inline 32-bit multiplication on the 68000, and a late peephole pass.
- One patch cut the gap to GCC in Doom for the Atari ST from 27% to under 6%.

68000 cycles at -O2, compared with GCC 16.2.0 (negative means clang is faster):

| Program | Difference |
|---|---|
| zlib compress | -20.2% |
| zlib CRC-32 | -18.9% |
| Doom (Atari ST port) | -15.2% |
| CoreMark | -8.4% |
| zlib uncompress | -2.8% |
| Two Atari ST games, played | -5.3% to +1.1% |

- The two games are 10.5% and 17.0% smaller than with the same GCC.
- This GCC has two patches that it needs to build for the 68000. Each compiler uses its own support library, so part of
  the speed difference comes from there.
- Against a GCC with 37 more 68000 patches, clang is still 2.2% to 19% slower on the C programs, but its code is 11.9%
  smaller over 1,589 GCC test programs.

## Testing

- GCC's `c-torture/execute` on the 68000 at -O2: 1,553 of 1,702 programs pass, with no compiler crashes. The rest are
  mostly GCC-only extensions or programs that also fail with GCC in this setup. 11 give a wrong result or time out; none
  is a known M68k bug.
- 4,400 random integer programs across the 68000, 68020, 68040 and ColdFire, compared with a PC: no differences.
- Linux 7.3.5 for the Atari ST, built with clang, GNU `as` and `ld`, boots in an emulator. The kernel's own tests give the
  same results as with GCC. This needed three more small fixes, which are not in the 42 patches.
- The LLVM M68k tests pass, but I regenerated the expected output of most of them because the generated code changed.

## Limits

- Everything ran in emulators (Musashi, Hatari, QEMU), not on real hardware.
- The patches are for 23.1.8 and need porting to main.
- Many patches combine several changes. I would split them into small pull requests, wrong-code fixes first, each with
  its own test.
