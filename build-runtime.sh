#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Build the runtime libraries for programs compiled with our clang:
#   libclang_softfp.a    68020+ with -msoft-float: float/double helpers returning in
#                        %d0. Programs that use the FPU do not need it.
#   libclang_rt68000.a   68000/68010, no FPU: 32-bit multiply/divide, 64-bit and
#                        float/double helpers, and memcpy & co.
#   libclang_rtcf.a      the same for every ColdFire CPU
# usage: build-runtime.sh [output folder]
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
export bin="${BIN:-$root/install/bin}"; out="${1:-$root/install/lib/m68k}"
export src="$root/llvm-project/compiler-rt/lib/builtins" root
tmp="$(mktemp -d)"; export tmp; trap 'rm -rf "$tmp"' EXIT
mkdir -p "$out" "$tmp/fp" "$tmp/00" "$tmp/cf"
fp=(adddf3 addsf3 subdf3 subsf3 muldf3 mulsf3 divdf3 divsf3 negdf2 negsf2
    comparedf2 comparesf2 extendsfdf2 truncdfsf2 powidf2 powisf2
    fixdfsi fixsfsi fixdfdi fixsfdi fixunsdfsi fixunssfsi fixunsdfdi fixunssfdi
    floatsidf floatsisf floatdidf floatdisf
    floatunsidf floatunsisf floatundidf floatundisf fp_mode)
int=(muldi3 divdi3 moddi3 udivdi3 umoddi3 udivmoddi4 divmoddi4 ashldi3 ashrdi3
     lshrdi3 cmpdi2 ucmpdi2 negdi2 mulosi4 mulodi4 clzsi2 clzdi2 ctzsi2
     ctzdi2 ffssi2 ffsdi2 popcountsi2 popcountdi2 paritysi2 paritydi2 bswapsi2
     bswapdi2)
cc() { # output, cpu, source
  "$bin/clang" --target=m68k-linux-gnu -mcpu="$2" -msoft-float -O2 -fno-pic -Xclang -mcmodel=large \
    -fomit-frame-pointer -fno-builtin -ffreestanding -w -c "$3" -o "$1" 2>"$1.err" ||
    { echo "FAILED $3 ($2): $(grep -m1 -E 'error|Assertion|UNREACHABLE' "$1.err")"; exit 1; }
}
export -f cc
{ for f in "${fp[@]}"; do echo "fp/$f.o 68020 $src/$f.c"; done
  for f in "${fp[@]}" "${int[@]}"; do
    [[ $f =~ ^(add|sub|mul|div)[ds]f3$ ]] || echo "00/$f.o 68000 $src/$f.c"
  done
  for f in "${fp[@]}" "${int[@]}" divsi3 modsi3 udivsi3 umodsi3; do
    echo "cf/$f.o 5206 $src/$f.c"
  done
  echo "00/mem.o 68000 $root/runtime/mem.c"
  echo "cf/mem.o 5206 $root/runtime/mem.c"
} | xargs -P "${JOBS:-4}" -L1 bash -c 'cc "$tmp/$0" "$1" "$2"'
for f in int68000 float68000 double68000; do
  m68k-linux-gnu-as -m68000 "$root/runtime/$f.S" -o "$tmp/00/$f.o"
done
rm -f "$out"/libclang_{softfp,rt68000,rtcf}.a
"$bin/llvm-ar" rcs "$out/libclang_softfp.a" "$tmp"/fp/*.o
"$bin/llvm-ar" rcs "$out/libclang_rt68000.a" "$tmp"/00/*.o
"$bin/llvm-ar" rcs "$out/libclang_rtcf.a" "$tmp"/cf/*.o
echo "built libclang_softfp.a, libclang_rt68000.a and libclang_rtcf.a in $out"
