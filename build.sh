#!/usr/bin/env bash
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Fetch LLVM, apply the M68k fixes in patches/, then configure, build and
# install clang with the (experimental) M68k backend into ./install.
# Override with e.g. JOBS=4 ./build.sh
set -euo pipefail
root="$(cd "$(dirname "$0")" && pwd)"
jobs="${JOBS:-8}"
tag=llvmorg-23.1.8
src="$root/llvm-project"

if [[ ! -d "$src" ]]; then
  git clone --depth 1 -b "$tag" https://github.com/llvm/llvm-project.git "$src"
fi
# The stamp lists the patches that this checkout already has. Old versions of this
# script left it empty after 0001 to 0007.
stamp="$src/.git/m68k-patches-applied"
if [[ -e "$stamp" && ! -s "$stamp" ]]; then
  (cd "$root/patches" && ls 000[1-7]-*.patch) > "$stamp"
fi
for patch in "$root"/patches/*.patch; do
  name="$(basename "$patch")"
  grep -qxF "$name" "$stamp" 2>/dev/null && continue
  git -C "$src" apply "$patch"
  echo "$name" >> "$stamp"
done

cmake -G Ninja -S "$root/llvm-project/llvm" -B "$root/build" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_INSTALL_PREFIX="$root/install" \
  -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ \
  -DLLVM_ENABLE_PROJECTS=clang \
  -DLLVM_TARGETS_TO_BUILD= \
  -DLLVM_EXPERIMENTAL_TARGETS_TO_BUILD=M68k \
  -DLLVM_DEFAULT_TARGET_TRIPLE=m68k-unknown-linux-gnu \
  -DLLVM_ENABLE_ASSERTIONS=ON \
  -DLLVM_USE_LINKER=mold \
  -DLLVM_CCACHE_BUILD=ON \
  -DLLVM_PARALLEL_LINK_JOBS=2 \
  -DLLVM_INCLUDE_BENCHMARKS=OFF \
  -DLLVM_INCLUDE_EXAMPLES=OFF

ninja -C "$root/build" -j "$jobs"
ninja -C "$root/build" install
"$root/build-runtime.sh"
