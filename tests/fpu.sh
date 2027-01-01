#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Hardware floating point: every operation against the PC, calls between clang and gcc.
# usage: fpu.sh [rounds]; QEMU, BIN and JOBS: see run.sh
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; export here bin="${BIN:-$here/../install/bin}" qemu="${QEMU:-qemu-m68k}"
export n="${1:-3000}" t="$(mktemp -d)"; trap 'rm -rf "$t"' EXIT
export flags="--target=m68k-linux-gnu -fno-pic -Xclang -mcmodel=large -ffp-contract=off"
gcc -O1 -ffp-contract=off "$here/fpu.c" -o "$t/pc" -lm && "$t/pc" "$n" 7 > "$t/want" || exit 2
values() { # cpu opt
  local id="values-$1$2" excess=0; [[ $1 == 680[23]0 ]] && excess=1
  "$bin/clang" $flags -mcpu=$1 $2 -c "$here/fpu.c" -o "$t/$id.o" && m68k-linux-gnu-gcc -static "$t/$id.o" -lm -o "$t/$id" &&
  "$qemu" "$t/$id" "$n" 7 > "$t/$id.got" && r="$(python3 "$here/fpu-compare.py" "$t/want" "$t/$id.got" $excess 2>&1)" &&
  echo "PASS $id" || echo "FAIL $id ${r:-}"
}
calls() { # cpu opt caller callee
  local id="calls-$1$2-$3-$4" part cc=(); mkdir -p "$t/$id"
  for part in CALLER:$3 CALLEE:$4; do
    if [[ ${part#*:} == gcc ]]; then cc=(m68k-linux-gnu-gcc -m$1); else cc=("$bin/clang" $flags -mcpu=$1); fi
    "${cc[@]}" $2 -w -D${part%:*} -c "$here/fpu-calls.c" -o "$t/$id/${part%:*}.o" || { echo "FAIL build $id"; return; }
  done
  m68k-linux-gnu-gcc -static "$t/$id/CALLER.o" "$t/$id/CALLEE.o" -o "$t/$id/x" && "$qemu" "$t/$id/x" > "$t/$id/got" &&
  [[ "$(cat "$t/$id/got")" == $'-3.9374196e+12\n1385\ngood' ]] && echo "PASS $id" || echo "FAIL $id: $(tr '\n' ' ' < "$t/$id/got")"
}
export -f values calls
{ for c in 68020 68030 68040 68060; do for o in -O0 -O1 -O2 -Os; do
    echo values $c $o
    for p in "clang clang" "clang gcc" "gcc clang"; do echo calls $c $o $p; done
  done; done; } | xargs -P "${JOBS:-4}" -L1 bash -c '"$@"' _ | sort | tee "$t/results"
! grep -q ^FAIL "$t/results"
