#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Compare the memory of two builds of a game after run_game: every variable (by
name and size) must have the same contents, except pointers into the program.

usage: compare_state.py <gcc elf> <gcc dump> <clang elf> <clang dump>
"""
import re, subprocess, sys

def symbols(elf):
    out = subprocess.run(["m68k-linux-gnu-nm", "-S", elf], capture_output=True, text=True).stdout
    return {re.sub(r"\.\d+$", "", p[3]): (int(p[0], 16), int(p[1], 16))
            for p in map(str.split, out.splitlines()) if len(p) == 4 and p[2] in "bBdD"}

a, da, b, db = symbols(sys.argv[1]), open(sys.argv[2], "rb").read(), symbols(sys.argv[3]), open(sys.argv[4], "rb").read()
same = total = 0
for n in sorted(a.keys() & b.keys()):
    (x, sx), (y, sy) = a[n], b[n]
    if sx != sy:
        continue
    total += sx
    diff = [i for i in range(sx) if da[x + i] != db[y + i]]
    if diff:
        print(f"{n}: {len(diff)} of {sx} bytes differ, first at {diff[0]}: "
              f"{da[x + (diff[0] & ~3):][:4].hex()} {db[y + (diff[0] & ~3):][:4].hex()}")
    else:
        same += sx
print(f"{same} of {total} bytes are the same")
