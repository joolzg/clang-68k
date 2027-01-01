#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""usage: fpu-random.py first count [clang]. Random programs with float, double and integer conditions,
compared with the PC. All numbers are exact, so that 80-bit registers give the same results."""
import os, random, subprocess, sys, tempfile, concurrent.futures as cf
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
T = tempfile.mkdtemp()
CLANG = sys.argv[3] if len(sys.argv) > 3 else os.environ.get('BIN', R + '/install/bin') + '/clang'
QEMU = os.environ.get('QEMU', 'qemu-m68k')
def program(seed):
    r = random.Random(seed); nd, ns, ni = r.randint(3, 9), r.randint(1, 5), r.randint(2, 7)
    D = [f'd{i}' for i in range(nd)]; S = [f's{i}' for i in range(ns)]; I = [f'i{i}' for i in range(ni)]; C = ['c0', 'h0', 'l0']
    K = ['0.5', '1.0', '-2.0', '0.25', '3.0', '-0.75', '0.0', '8.0']
    def fp(n):
        k = r.random()
        if n <= 0 or k < .3: return r.choice(D * 2 + S + K + [f'(double){r.choice(I + C)}', f'p[{r.randint(0, 7)}]', f'q[{r.randint(0, 7)}]'])
        if k < .7: return f'({fp(n-1)} {r.choice("+-")} {fp(n-1)})'
        if k < .8: return f'({fp(n-1)} * {r.choice(K)})'
        if k < .88: return f'({cond(n-1)} ? {fp(n-1)} : {fp(n-1)})'
        return r.choice([f'-({fp(n-1)})', f'__builtin_fabs({fp(n-1)})', f'(float)N({fp(n-1)})', f'g({fp(n-1)}, {it(n-1)})'])
    def it(n):
        k = r.random()
        if n <= 0 or k < .35: return r.choice(I * 2 + C + [str(r.randint(-9, 99)), f'v[{r.randint(0, 7)}]'])
        if k < .7: return f'({it(n-1)} {r.choice(["+", "-", "^", "&", "|"])} {it(n-1)})'
        if k < .8: return f'(int)N({fp(n-1)})'
        if k < .9: return f'({cond(n-1)} ? {it(n-1)} : {it(n-1)})'
        return f'({cond(n-1)})'
    def cond(n):
        k = r.random(); op = r.choice(['<', '<=', '>', '>=', '==', '!='])
        if k < .5 or n <= 0: return f'({fp(n-1)} {op} {fp(n-1)})'
        if k < .7: return f'({it(n-1)} {op} {it(n-1)})'
        if k < .75: return f'__builtin_isunordered({fp(n-1)}, nan_)'
        if k < .85: return f'!{cond(n-1)}'
        return f'({cond(n-1)} {r.choice(["&&", "||", "|", "^"])} {cond(n-1)})'
    def stmt(n):
        k = r.random()
        if k < .4: x = r.choice(D); return f'{x} = N({fp(3)});'
        if k < .5: x = r.choice(S); return f'{x} = N({fp(2)});'
        if k < .62: x = r.choice(I + C); return f'{x} = {it(3)};'
        if k < .7: return r.choice([f'p[{it(1)} & 7] = N({fp(2)});', f'q[{it(1)} & 7] = N({fp(2)});', f'v[{it(1)} & 7] = {it(2)};'])
        if k < .92 or n <= 0:
            t = r.random(); x, y = r.choice(D), r.choice(I)
            if t < .4: return f'if ({cond(2)}) {{ {x} = N({fp(1)}); {y} += {it(1)}; }}'
            return f'if ({cond(2)}) {{ {stmt(n-1)} }} else {{ {stmt(n-1)} }}'
        return f'for (int j{n} = 0; j{n} < {r.randint(2, 5)}; ++j{n}) {{ {stmt(n-1)} {stmt(n-1)} if ({cond(1)}) break; }}'
    ds = ', '.join(f'{x} = p[{i % 8}]' for i, x in enumerate(D)); ss = ', '.join(f'{x} = q[{i}]' for i, x in enumerate(S)); is_ = ', '.join(f'{x} = v[{i}]' for i, x in enumerate(I))
    body = '\n    '.join(stmt(2) for _ in range(r.randint(5, 14)))
    out = ' '.join(f'p[{i % 8}] = N(p[{i % 8}] + {x});' for i, x in enumerate(D)) + ' ' + ' '.join(f'v[{i}] ^= {x};' for i, x in enumerate(I)) + f' q[0] = N(s0 + c0 + h0 + (int)l0);'
    return f'''#include <stdio.h>
static volatile double nan_ = 0;
/* A multiple of 1/16 below 4096, so that every result is exact */
static inline double N(double a) {{ return a < 4096 && a > -4096 ? (double)(int)(a * 16) * 0.0625 : a > 0 ? 7.5 : -3.25; }}
static __attribute__((noinline)) double g(double a, int b) {{ return (b & 1 ? a : -a) + (b & 7); }}
__attribute__((noinline)) int f(double *p, float *q, int *v, int n) {{
  double {ds}; float {ss}; int {is_}; signed char c0 = n; short h0 = v[7]; long long l0 = v[6];
  for (int m = 0; m < n; ++m) {{
    {body}
  }}
  {out}
  return i0;
}}
int main(void) {{
  double p[8]; float q[8]; int v[8];
  for (int n = 0; n < 24; ++n) {{
    for (int k = 0; k < 8; ++k) {{ p[k] = (k * 37 + n * 11) % 41 * 0.25 - 4; q[k] = (k * 13 + n * 7) % 29 * 0.5 - 6; v[k] = (k * 29 + n * 5) % 53 - 20; }}
    int r = f(p, q, v, n % 6 + 1);
    printf("%d", r); for (int k = 0; k < 8; ++k) printf(" %.10g %.10g %d", p[k], q[k], v[k]);
    puts("");
  }}
}}
'''
def one(seed):
    b = f'{T}/{seed}'; open(b + '.c', 'w').write(program(seed)); bad = []
    run = lambda c, **k: subprocess.run(c, capture_output=True, text=True, timeout=60, **k)
    if run(['gcc', '-w', '-O1', '-ffp-contract=off', '-fwrapv', '-fexcess-precision=standard', b + '.c', '-o', b + '.pc']).returncode: return [f'{seed}: PC']
    want = run([b + '.pc']).stdout
    for cpu, o in [('68020', '-O2'), ('68040', '-O2'), ('68060', '-Os'), ('68060', '-O2'), ('68040', '-O1'), random.Random(seed).choice([('68020', '-O0'), ('68060', '-O0')])]:
        r = run([CLANG, '--target=m68k-linux-gnu', '-mcpu=' + cpu, o, '-w', '-fwrapv', '-ffp-contract=off', '-fno-pic', '-Xclang', '-mcmodel=large', '-mllvm', '-verify-machineinstrs', '-c', b + '.c', '-o', b + '.o'])
        if r.returncode: bad.append(f'{seed} {cpu} {o}: CRASH ' + next((l for l in r.stderr.splitlines() if 'Bad' in l or 'rror' in l or 'Assert' in l), '')[:150]); continue
        run(['m68k-linux-gnu-gcc', '-static', b + '.o', '-o', b + '.x'])
        if run([QEMU, b + '.x']).stdout != want: bad.append(f'{seed} {cpu} {o}: WRONG')
    if not bad: [os.remove(b + e) for e in ('.c', '.o', '.x', '.pc')]
    return bad
first, count = int(sys.argv[1]), int(sys.argv[2])
with cf.ThreadPoolExecutor(int(os.environ.get("JOBS", 4))) as pool:
    res = [x for l in pool.map(one, range(first, first + count)) for x in l]
print(f'{count} programs, {len(res)} failures'); print('\n'.join(res[:25]))
if res: sys.exit('the programs are in ' + T)
os.rmdir(T)
