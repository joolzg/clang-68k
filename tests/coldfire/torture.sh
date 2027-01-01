#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Run gcc.c-torture/execute programs on a ColdFire CPU of QEMU, and let GNU as check that
# the CPU has all instructions.
# usage: torture.sh <dir with *.c> <results file> <cpu: 5206, 5208 or 5475> [-O levels...]
# GNU as does not know the @GOTPCREL of position-independent code (MODEL=-fPIC), so that is
# only run. QEMU: qemu-m68k. REFGCC: a gcc that supports ColdFire; tests that fail with it as well are
# skipped.
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
export here bin="${BIN:-$here/../../install/bin}" qemu="${QEMU:-qemu-m68k}" ref="${REFGCC:-m68k-linux-gnu-gcc}"
export rt="${RTCF:-$here/../../install/lib/m68k/libclang_rtcf.a}" dir="$1" cpu="$3"; res="$2"; shift 3
case $cpu in 5206) export model=m5206;; 5208) export model=m5208;; *) export model=cfv4e;; esac
export tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT; prlimit --pid $$ --core=1:1
export LLVM_DISABLE_SYMBOLIZATION=1
export cf="--target=m68k-linux-gnu -mcpu=$cpu -msoft-float ${MODEL--fno-pic -Xclang -mcmodel=large} -w -std=gnu89 -fno-addrsig"
export ld="--no-warn-rwx-segments --gc-sections"
m68k-linux-gnu-as -mcpu=$cpu "$here/start.S" -o "$tmp/start.o"
"$bin/clang" $cf -fno-pic -Xclang -mcmodel=large -O1 -ffreestanding -c "$here/../m68000/lib.c" -o "$tmp/lib.o" || exit 1
"$ref" -mcpu=$cpu -msoft-float -w -O1 -ffreestanding -c "$here/../m68000/lib.c" -o "$tmp/reflib.o" || exit 1
exe() { timeout 20 "$qemu" -cpu $model "$1" 2>&1 >/dev/null; }
one() {
  local f="$dir/$1.c" o="$2" t="$tmp/$1$2" why out rc
  if ! timeout 20 "$bin/clang" $cf "$o" -c "$f" -o "$t.o" 2>"$t.err"; then
    if grep -qE 'error in backend|LLVM ERROR|Assertion|UNREACHABLE|PLEASE submit' "$t.err"; then
      why="CRASH $(grep -m1 -oE '(error in backend|LLVM ERROR).{0,90}|Assertion.{0,90}|UNREACHABLE.*' "$t.err")"
    else why="REJECT $(grep -m1 -oE 'error: .{0,70}' "$t.err")"; fi
  elif [[ $cf != *PIC* ]] && ! { "$bin/clang" $cf "$o" -S "$f" -o "$t.s" && m68k-linux-gnu-as -mcpu=$cpu "$t.s" -o "$t.gas.o"; } 2>"$t.err"; then
    why="ASM $(grep -m1 -oE 'Error: .{0,90}' "$t.err")"
  elif ! m68k-linux-gnu-ld $ld "$tmp/start.o" "$t.o" "$tmp/lib.o" "$rt" -o "$t.x" 2>"$t.err"; then
    why="LINK $(grep -m1 -oE 'undefined reference.*|relocation.{0,60}' "$t.err")"
  else out="$(exe "$t.x")"; rc=$?; [[ $rc == 0 ]] && why=PASS || why="RUN exit $rc ${out:0:60}"; fi
  if [[ $why != PASS ]]; then
    { "$ref" -mcpu=$cpu -msoft-float -w -std=gnu89 "$o" -nostdlib -static -Wl,--no-warn-rwx-segments,--gc-sections \
        "$tmp/start.o" "$f" "$tmp/reflib.o" "$rt" -o "$t.g.x" && exe "$t.g.x"; } >/dev/null 2>&1 || why="SKIP reference fails too"
  fi
  rm -f "$t".*; echo "$o $1 ${why//$'\n'/ }"
}
export -f one exe
for o in "${@:--O2}"; do for f in "$dir"/*.c; do echo "$(basename "$f" .c) $o"; done; done \
  | xargs -P "${JOBS:-4}" -L1 bash -c 'one "$0" "$1"' > "$res"
awk '{c[$1" "$3]++} END{for(k in c)print k,c[k]}' "$res" | sort
