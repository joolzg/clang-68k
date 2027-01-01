#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Compare two outputs of fpu.c. usage: fpu-compare.py want got excess

With excess = 1 the last bit of a result may differ: a 68881 calculates with 80
bits and rounds again when it stores the number, like gcc does. The rounding of
a denormal number can differ on every CPU for the same reason.
"""
import collections, sys

want, got = ([l.split() for l in open(f)] for f in sys.argv[1:3])
excess = int(sys.argv[3])
wrong = collections.Counter(); last = collections.Counter(); example = {}
if len(want) != len(got):
    sys.exit(f'{len(got)} lines, expected {len(want)}')
for (name, x), (name2, y) in zip(want, got):
    if name == name2 and x == y:
        continue
    ok = False
    if name == name2 and x[0] != 'i':
        single = x[0] == 's'
        a, b = (int(v.lstrip('s'), 16) for v in (x, y))
        exponent = a >> 23 & 255 if single else a >> 52 & 2047
        ok = abs(a - b) == 1 and (excess or exponent <= 1)
    if ok:
        last[name] += 1
    else:
        wrong[name] += 1; example[name] = f'{x} {y}'
# Rounding twice is rare: 1 in 2048 for double.
if sum(last.values()) * 100 > len(want):
    sys.exit(f'too many differences in the last bit: {dict(last)}')
if wrong:
    sys.exit(f'{dict(wrong)} {example}')
