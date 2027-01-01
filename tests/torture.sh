#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Run gcc.c-torture/execute programs through clang (M68k) and qemu.
# usage: torture.sh <dir with *.c> <results file> [-O levels...]
# CPU: default 68020. Only counts a failure if the same program works when built with gcc.
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
export bin="${BIN:-$here/../install/bin}" qemu="${QEMU:-qemu-m68k}"
export cpu="${CPU:-68020}" dir="$1"; res="$2"; shift 2
tmp="$(mktemp -d)"; export tmp; trap 'rm -rf "$tmp"' EXIT; # A core limit of 1 byte also stops piped crash handlers such as apport.
prlimit --pid $$ --core=1:1
one() {
  local f="$dir/$1.c" o="$2" t="$tmp/$1$2" why
  if ! timeout 20 "$bin/clang" --target=m68k-linux-gnu -mcpu="$cpu" "$o" -std=gnu89 -w -fno-pic \
       -Xclang -mcmodel=large -c "$f" -o "$t.o" 2>"$t.err"; then
    if grep -qE 'LLVM ERROR|Assertion|UNREACHABLE|PLEASE submit|signal' "$t.err"; then
      why="CRASH $(grep -m1 -oE 'LLVM ERROR.{0,70}|Assertion.{0,90}|UNREACHABLE.*|Cannot .{0,60}' "$t.err")"
    else why="REJECT $(grep -m1 -oE 'error: .{0,70}' "$t.err")"; fi
  elif ! m68k-linux-gnu-gcc -static "$t.o" -lm -o "$t.x" 2>"$t.err"; then
    why="LINK $(grep -m1 -oE 'undefined reference.*|relocation.{0,60}' "$t.err")"
  else timeout 10 "$qemu" "$t.x" >/dev/null 2>&1; local rc=$?; [[ $rc == 0 ]] && why=PASS || why="RUN exit $rc"; fi
  if [[ $why != PASS ]]; then
    { m68k-linux-gnu-gcc -m"$cpu" "$o" -std=gnu89 -w -static "$f" -lm -o "$t.g" && timeout 10 "$qemu" "$t.g"; } >/dev/null 2>&1 || why="SKIP gcc fails too"
  fi
  rm -f "$t".*; echo "$o $1 $why"
}
export -f one
for o in "${@:--O2}"; do for f in "$dir"/*.c; do echo "$(basename "$f" .c) $o"; done; done \
  | xargs -P "${JOBS:-4}" -L1 bash -c 'one "$0" "$1"' > "$res"
awk '{c[$1" "$3]++} END{for(k in c)print k,c[k]}' "$res" | sort
