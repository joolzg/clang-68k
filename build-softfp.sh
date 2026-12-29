#!/usr/bin/env bash
# Build compiler-rt's soft-float helpers for M68k with our clang.
# clang expects float/double results in %d0/%d1; the hard-float libgcc returns
# several of them in %fp0, so FP code must be linked with this archive first.
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
bin="${BIN:-$root/install/bin}"; out="${1:-$root/install/lib/m68k}"
src="$root/llvm-project/compiler-rt/lib/builtins"
obj="$(mktemp -d)"; trap 'rm -rf "$obj"' EXIT
mkdir -p "$out"
fns=(adddf3 addsf3 subdf3 subsf3 muldf3 mulsf3 divdf3 divsf3 negdf2 negsf2
     comparedf2 comparesf2 extendsfdf2 truncdfsf2
     fixdfsi fixsfsi fixdfdi fixsfdi fixunsdfsi fixunssfsi fixunsdfdi fixunssfdi
     floatsidf floatsisf floatdidf floatdisf
     floatunsidf floatunsisf floatundidf floatundisf fp_mode)
export bin src obj
printf '%s\n' "${fns[@]}" | xargs -P 8 -I{} sh -c '"$bin/clang" --target=m68k-linux-gnu \
  -mcpu=68020 -O1 -fno-pic -Xclang -mcmodel=large -fno-builtin -ffreestanding -w \
  -c "$src/{}.c" -o "$obj/{}.o" 2>"$obj/{}.err" || { echo "FAILED {}"; grep -m2 -E "error|LLVM ERROR|Assertion" "$obj/{}.err"; exit 1; }'
rm -f "$out/libclang_softfp.a"
"$bin/llvm-ar" rcs "$out/libclang_softfp.a" "$obj"/*.o
echo "built $out/libclang_softfp.a"
