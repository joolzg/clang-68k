#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Compile each test with clang (M68k) at several -O levels and CPUs, link with
# GNU ld via the cross gcc, run under qemu-m68k, and compare with gcc's output.
# QEMU=/path/to/qemu-m68k overrides the emulator.
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
bin="${BIN:-$here/../install/bin}"
qemu="${QEMU:-qemu-m68k}"
gcc=m68k-linux-gnu-gcc
# Static glibc binaries exceed the +-32K reach of the default small code model.
flags="-fno-pic -Xclang -mcmodel=large"
# The 68000 and 68010 return float and double in %d0. The C library is for the 68020, so programs
# for them must not call its functions with such a result.
rt00="${RT68000:-$here/../install/lib/m68k/libclang_rt68000.a}"
# The last twenty-seven check themselves.
tests="smoke.c cxx.cpp fp.c libm.c fpu-pressure.c overflow.c carry.c frames.c args.c asm.c setjmp.c copy.c push.c far.c globals.c loops.c dbcc.c step.c lowword.c partreg.c asmflags.c shifts.c divide.c bigarg.c switch.c bitfield.c search.c multiply.c guarded.c asmregs.c globalregs.c unwind.cpp"
out="$(mktemp -d)"; trap 'rm -rf "$out"' EXIT
command -v "$qemu" >/dev/null || { echo "qemu-m68k not found; set QEMU"; exit 2; }

for src in $tests; do
  [[ $src == unwind.cpp ]] && { ref=m68k-linux-gnu-g++; noeh=; } || { ref="$gcc"; noeh="-fno-exceptions -fno-rtti"; }
  "$ref" -O1 -static $noeh "$here/$src" -lm -o "$out/$src.ref" 2>"$out/$src.referr" \
    && timeout 20 "$qemu" "$out/$src.ref" >"$out/$src.want" \
    || { echo "REFERENCE FAILED $src"; cat "$out/$src.referr"; exit 2; }
done

one() { # src opt cpu
  local id="$1-$2-$3" cc="$bin/clang" extra=()
  [[ $1 == *.cpp ]] && { cc="$bin/clang++"; extra=(-fno-exceptions -fno-rtti); }
  [[ $1 == unwind.cpp ]] && extra=()
  if ! timeout 60 "$cc" --target=m68k-linux-gnu -mcpu="$3" ${2/+/ } "${extra[@]}" $flags -c "$here/$1" -o "$out/$id.o" 2>"$out/$id.err"; then
    echo "FAIL compile $id: $(grep -m1 -E 'error|Assertion|LLVM ERROR|UNREACHABLE' "$out/$id.err")"; return; fi
  local lib=; [[ $3 == 680[01]0 ]] && lib="-Wl,-z,muldefs $rt00"
  if ! m68k-linux-gnu-g++ -static "$out/$id.o" $lib -lm -o "$out/$id" 2>"$out/$id.err"; then
    echo "FAIL link $id: $(head -1 "$out/$id.err")"; return; fi
  timeout 20 "$qemu" "$out/$id" >"$out/$id.got"; local rc=$?
  if [[ $rc != 0 ]] || ! cmp -s "$out/$id.got" "$out/$1.want"; then
    echo "FAIL run $id (exit $rc): $(diff "$out/$1.want" "$out/$id.got" | sed -n 2,4p | tr '\n' '|')"; return; fi
  echo "PASS $id"
}

for src in $tests; do cpus="68020 68040"; [[ $src =~ ^(guarded|asmregs|globalregs)\.c$ ]] && cpus="68000 68010 68020 68030 68040 68060"
  for opt in -O0 -O1 -O2 -Os -O2+-g; do for cpu in $cpus; do
  one "$src" "$opt" "$cpu" &
done; done; wait; done | sort | tee "$out/results"
! grep -q ^FAIL "$out/results"
