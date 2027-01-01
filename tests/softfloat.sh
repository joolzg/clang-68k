#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Software floating point must give the same bits as the PC, for the 68000 and the 68020 with -msoft-float.
# usage: softfloat.sh [rounds]; QEMU and BIN: see run.sh
set -uo pipefail
here="$(cd "$(dirname "$0")" && pwd)"; bin="${BIN:-$here/../install/bin}"; lib="${LIB:-$here/../install/lib/m68k}"
qemu="${QEMU:-qemu-m68k}"; n="${1:-100000}"; t="$(mktemp -d)"; trap 'rm -rf "$t"' EXIT
one() { # program cpu
  local rt="$lib/libclang_softfp.a" id="$1-$2"; [[ $2 == 68000 ]] && rt="-Wl,-z,muldefs $lib/libclang_rt68000.a"
  "$bin/clang" --target=m68k-linux-gnu -mcpu="$2" -msoft-float -O2 -w -fno-pic -Xclang -mcmodel=large -ffp-contract=off -c "$here/$1.c" -o "$t/$id.o" &&
  m68k-linux-gnu-gcc -static "$t/$id.o" $rt -o "$t/$id" || { echo "FAIL build $id"; return; }
  for seed in 1 2; do
    "$t/$1" "$n" $seed > "$t/$id.want"; "$qemu" "$t/$id" "$n" $seed > "$t/$id.got"
    cmp -s "$t/$id.want" "$t/$id.got" && echo "PASS $id seed $seed" ||
      echo "FAIL $id seed $seed: $(diff "$t/$id.want" "$t/$id.got" | grep '^<' | cut -d' ' -f2 | tr '\n' ' ')"
  done
}
for p in softfloat softfloat-hard; do gcc -O1 -w -ffp-contract=off "$here/$p.c" -o "$t/$p" || exit 2; done
for p in softfloat softfloat-hard; do for c in 68000 68020; do one $p $c & done; done | sort | tee "$t/results"
! grep -q ^FAIL "$t/results"
