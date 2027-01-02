#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Compare the addresses in absolute.c from clang's assembler and GNU as. Link abi.c from every combination of clang and gcc and run it on the 68000 emulator.
# Then run ../far.c, which needs branches over more than 32 KB, ../globals.c, ../loops.c,
# ../lowword.c, ../partreg.c, ../asmflags.c, ../shifts.c, ../divide.c, ../bigarg.c, ../switch.c, ../bitfield.c, ../search.c, ../multiply.c, ../guarded.c, ../asmregs.c, ../globalregs.c and interrupts.c.
# RUN68000, REFGCC, RT68000, BIN: see torture.sh
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; bin="${BIN:-$here/../../install/bin}"; ref="${REFGCC:-m68k-linux-gnu-gcc}"
rt="${RT68000:-$here/../../install/lib/m68k/libclang_rt68000.a}"; t="$(mktemp -d)"; trap 'rm -rf "$t"' EXIT; bad=0
cc() { case $1 in
  clang) "$bin/clang" --target=m68k-linux-gnu -mcpu=68000 -fno-pic -Xclang -mcmodel=large "${@:2}";;
  gcc) "$ref" -m68000 "${@:2}";; esac; }
m68k-linux-gnu-as -m68000 "$here/start.S" -o "$t/start.o"
cc clang -O1 -ffreestanding -w -c "$here/lib.c" -o "$t/lib.o"
for a in clang gcc; do for b in clang gcc; do for o in -O0 -O2; do
  cc $a $o -DPART=1 -c "$here/abi.c" -o "$t/1.o" && cc $b $o -DPART=2 -c "$here/abi.c" -o "$t/2.o" &&
  m68k-linux-gnu-ld -T "$here/link.ld" --no-warn-rwx-segments --gc-sections "$t/start.o" "$t/2.o" "$t/1.o" "$t/lib.o" "$rt" \
    "$(cc gcc -print-libgcc-file-name)" -o "$t/x" && m68k-linux-gnu-objcopy -O binary "$t/x" "$t/bin" &&
  "${RUN68000:?}" "$t/bin" 20000000; rc=$?
  [[ $rc == 0 ]] && r=ok || { r="FAILED (check $rc)"; bad=1; }
  echo "callee $a, caller $b, $o: $r"
done; done; done
adr() { m68k-linux-gnu-objdump -d --no-show-raw-insn "$1" | grep -oE '[0-9a-f]+ <[a-z]+[+]0x|[0-9a-f]+$' | cut -d' ' -f1; }
for o in -O0 -O2; do
  cc clang $o -c "$here/absolute.c" -o "$t/own.o" && cc clang $o -fno-integrated-as -S "$here/absolute.c" -o "$t/gas.s" &&
  m68k-linux-gnu-as -m68000 "$t/gas.s" -o "$t/gas.o" && [[ -n "$(adr "$t/own.o")" && "$(adr "$t/own.o")" == "$(adr "$t/gas.o")" ]] &&
  ! m68k-linux-gnu-nm "$t/gas.o" | grep -q ' U ' && r=ok || { r=FAILED; bad=1; }
  echo "absolute.c, both assemblers, $o: $r"
done
for f in ../far ../globals ../loops ../lowword ../partreg ../asmflags ../shifts ../divide ../bigarg ../switch ../bitfield ../search ../multiply ../guarded ../asmregs ../globalregs interrupts; do for o in -O0 -O1 -O2 -Os; do
  cc clang $o -c "$here/$f.c" -o "$t/far.o" &&
  m68k-linux-gnu-ld -T "$here/link.ld" --no-warn-rwx-segments --gc-sections "$t/start.o" "$t/far.o" "$t/lib.o" "$rt" \
    "$(cc gcc -print-libgcc-file-name)" -o "$t/x" && m68k-linux-gnu-objcopy -O binary "$t/x" "$t/bin" &&
  "${RUN68000:?}" "$t/bin" 200000000; rc=$?
  [[ $rc == 0 ]] && r=ok || { r="FAILED (check $rc)"; bad=1; }
  echo "${f#../}.c, $o: $r"
done; done
exit $bad
