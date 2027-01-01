#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Run gcc.c-torture/execute programs on the strict 68000 emulator.
# usage: torture.sh <dir with *.c> <results file> [-O levels...]
# RUN68000: run68000 binary (see README). REFGCC: a gcc that supports -m68000;
# tests that fail with it as well are skipped. MODEL="-fno-pic" selects the small code
# model, which is the default of clang, instead of the large one.
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
export here bin="${BIN:-$here/../../install/bin}" run="${RUN68000:?}" ref="${REFGCC:-m68k-linux-gnu-gcc}"
export rt="${RT68000:-$here/../../install/lib/m68k/libclang_rt68000.a}" dir="$1"; res="$2"; shift 2
export tmp="$(mktemp -d)"; trap 'rm -rf "$tmp"' EXIT; prlimit --pid $$ --core=1:1
export cf="--target=m68k-linux-gnu -mcpu=68000 ${MODEL--fno-pic -Xclang -mcmodel=large} -w -std=gnu89"
export ld="-T $here/link.ld --no-warn-rwx-segments --gc-sections"
m68k-linux-gnu-as -m68000 "$here/start.S" -o "$tmp/start.o"
# The heap is too big for the small code model.
"$bin/clang" $cf -Xclang -mcmodel=large -O1 -ffreestanding -c "$here/lib.c" -o "$tmp/lib.o"
"$ref" -m68000 -w -O1 -ffreestanding -c "$here/lib.c" -o "$tmp/reflib.o"
"$ref" -m68000 -w -O1 -ffreestanding -fno-tree-loop-distribute-patterns -c "$here/../../runtime/mem.c" -o "$tmp/refmem.o"
exe() { m68k-linux-gnu-objcopy -O binary "$1.x" "$1.bin" && timeout 20 "$run" "$1.bin" 200000000 2>&1 >/dev/null; }
one() {
  local f="$dir/$1.c" o="$2" t="$tmp/$1$2" why out rc
  if ! timeout 20 "$bin/clang" $cf "$o" -c "$f" -o "$t.o" 2>"$t.err"; then
    if grep -qE 'error in backend|Assertion|UNREACHABLE|PLEASE submit' "$t.err"; then
      why="CRASH $(grep -m1 -oE 'error in backend.{0,60}|Assertion.{0,90}|UNREACHABLE.*' "$t.err")"
    else why="REJECT $(grep -m1 -oE 'error: .{0,70}' "$t.err")"; fi
  elif ! m68k-linux-gnu-ld $ld "$tmp/start.o" "$t.o" "$tmp/lib.o" "$rt" -o "$t.x" 2>"$t.err"; then
    why="LINK $(grep -m1 -oE 'undefined reference.*|relocation.{0,60}' "$t.err")"
  else out="$(exe "$t")"; rc=$?; [[ $rc == 0 ]] && why=PASS || why="RUN exit $rc $out"; fi
  if [[ $why != PASS ]]; then
    { "$ref" -m68000 -w -std=gnu89 "$o" -nostdlib -static -T "$here/link.ld" -Wl,--no-warn-rwx-segments,--gc-sections \
        "$tmp/start.o" "$f" "$tmp/reflib.o" "$tmp/refmem.o" -lgcc -o "$t.g.x" && exe "$t.g"; } >/dev/null 2>&1 || why="SKIP reference fails too"
  fi
  rm -f "$t".*; echo "$o $1 $why"
}
export -f one exe
for o in "${@:--O2}"; do for f in "$dir"/*.c; do echo "$(basename "$f" .c) $o"; done; done \
  | xargs -P "${JOBS:-10}" -L1 bash -c 'one "$0" "$1"' > "$res"
awk '{c[$1" "$3]++} END{for(k in c)print k,c[k]}' "$res" | sort
