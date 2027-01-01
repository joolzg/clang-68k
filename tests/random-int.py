#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Random programs with arithmetic of 8 to 64 bits, compared with the compiler of the host.
usage: random-int.py <first seed> <number of programs> [cpu...]
The CPUs are 68000 to 68060, 5206, 5208 and 5475; default: 68000 68020 68040 5206 5208 5475.
BIN: folder with clang. HOSTCC: gcc or clang of the host. RT: folder with
libclang_rt68000.a and libclang_rtcf.a. QEMU: qemu-m68k. KEEP: folder for failing programs."""
import os, random, subprocess, sys, tempfile

here = os.path.dirname(os.path.abspath(__file__))
env = os.environ.get
BIN = env('BIN', here + '/../install/bin')
HOSTCC = env('HOSTCC', 'gcc')
RT = env('RT', here + '/../install/lib/m68k')
QEMU = env('QEMU', 'qemu-m68k')
MODEL = {'5475': 'cfv4e'}
TYPES = ['s8', 'u8', 's16', 'u16', 's32', 'u32', 's64', 'u64']
BITS = {t: int(t[1:]) for t in TYPES}

class Gen:
    def __init__(self, seed):
        self.r = random.Random(seed)
        self.vars = [(f'v{i}', self.r.choice(TYPES)) for i in range(8)]
        self.globals = [(f'g{i}', self.r.choice(TYPES)) for i in range(6)]
        self.arrays = [(f'a{i}', self.r.choice(TYPES)) for i in range(3)]

    def const(self):
        r = self.r
        return r.choice([str(r.randint(-9, 9)), str(r.randint(-300, 300)),
                         str(r.randint(-70000, 70000)), hex(r.getrandbits(32)) + 'u',
                         str(1 << r.randint(0, 30)), hex(r.getrandbits(64)) + 'ull'])

    def leaf(self):
        r = self.r
        k = r.random()
        if k < .45: return r.choice(self.vars)[0]
        if k < .65: return r.choice(self.globals)[0]
        if k < .8:  return f'{r.choice(self.arrays)[0]}[(u32)({r.choice(self.vars)[0]}) & 7]'
        if k < .85: return f'p->{r.choice("abcdef")}'
        return f'({self.const()})'

    # All arithmetic is done in an unsigned type, so nothing is undefined.
    def expr(self, depth):
        r = self.r
        if depth == 0 or r.random() < .1: return self.leaf()
        a, b = self.expr(depth - 1), self.expr(depth - 1)
        t = r.choice(TYPES); u = 'u' + t[1:]; w = u if BITS[t] >= 32 else 'u32'
        k = r.randrange(15)
        if k < 5: return f'(({t})(({w})({a}) {r.choice("+-*")} ({w})({b})))'
        if k < 7: return f'(({t})({a}) {r.choice("&|^")} ({t})({b}))'
        if k < 9: return f'(({t})({a}) {r.choice(["<", ">", "<=", ">=", "==", "!="])} ({t})({b}))'
        if k == 9: return f'(({t})(({w})({u})({a}) << (({b}) & {BITS[t] - 1})))'
        if k == 10: return f'(({t})({a}) >> (({b}) & {BITS[t] - 1}))'
        if k == 11: return f'(({t})({a}) ? ({b}) : {self.leaf()})'
        if k == 12:
            return f'(({u})({a}) {r.choice("/%")} (({u})(({u})({b}) | 1)))'
        if k == 13:
            n = r.randint(1, BITS[t] - 1)
            return f'(({u})((({w})({u})({a}) << {n}) | (({u})({a}) >> {BITS[t] - n})))'
        return r.choice([f'(~({t})({a}))', f'(!({a}))', f'(({t})-({w})({a}))',
                         f'__builtin_bswap32({a})', f'((({t})({a})) && ({b}))',
                         f'__builtin_popcount({a})', f'__builtin_clz((u32)({a}) | 1)',
                         f'(({t})({a}) / {r.choice([3, 5, 7, 10, 16, 100])})',
                         f'(({t})({a}) % {r.choice([3, 5, 7, 10, 16, 100])})'])

    def target(self):
        r = self.r
        k = r.random()
        if k < .6: return r.choice(self.vars)[0]
        if k < .8: return r.choice(self.globals)[0]
        if k < .9: return f'p->{r.choice("abcdef")}'
        return f'{r.choice(self.arrays)[0]}[{r.randrange(8)}]'

    def stmt(self, depth):
        r = self.r
        k = r.random()
        if depth and k < .15:
            return f'if ({self.expr(2)}) {{ {self.block(depth - 1)} }} else {{ {self.block(depth - 1)} }}'
        if depth and k < .25:
            v = f'i{depth}'
            return f'for (int {v} = 0; {v} < {r.randint(1, 9)}; {v}++) {{ {self.block(depth - 1)} v0 += {v}; }}'
        if k < .32:
            return f'{self.target()} = f{r.randrange(2)}({self.expr(1)}, {self.expr(1)}, {self.expr(1)});'
        # Not on signed types: they could overflow.
        return f'{self.target()} = {self.expr(3)};'

    def block(self, depth):
        return ' '.join(self.stmt(depth) for _ in range(self.r.randint(1, 4)))

    def program(self):
        r = self.r
        out = ['typedef signed char s8; typedef unsigned char u8; typedef short s16; typedef unsigned short u16;'
               'typedef int s32; typedef unsigned u32; typedef long long s64; typedef unsigned long long u64;',
               'int putchar(int);',
               'static void hex(u64 v) { for (int i = 60; i >= 0; i -= 4) putchar("0123456789abcdef"[v >> i & 15]); putchar(10); }',
               'struct S { s8 a; u16 b; s32 c; u8 d; s64 e; unsigned f : 11; } s = { 1, 2, 3, 4, 5, 6 };']
        out += [f'{t} {n} = ({t}){self.const()};' for n, t in self.globals]
        out += [f'{t} {n}[8] = {{ {", ".join(f"({t}){self.const()}" for _ in range(8))} }};' for n, t in self.arrays]
        for i in range(2):
            t = [r.choice(TYPES) for _ in range(4)]
            out.append(f'__attribute__((noinline)) {t[0]} f{i}({t[1]} x, {t[2]} y, {t[3]} z) '
                       f'{{ return ((u32)x {r.choice("+-*&|^")} (u32)y) {r.choice("+-&|^")} (u32)z; }}')
        for i in range(3):
            args = ', '.join(f'{t} {n}' for n, t in self.vars[:5])
            local = ' '.join(f'{t} {n} = ({t})({self.const()});' for n, t in self.vars[5:])
            body = '\n  '.join(self.stmt(2) for _ in range(6))
            check = ' '.join(f'hex({n});' for n, _ in self.vars)
            out.append(f'__attribute__((noinline)) void t{i}(struct S *p, {args}) {{ {local}\n  {body}\n  {check} }}')
        out.append('int main(void) {')
        for i in range(3):
            out.append(f'  t{i}(&s, {", ".join(self.const() for _ in range(5))});')
        out += [f'  hex({n});' for n, _ in self.globals]
        out += [f'  for (int i = 0; i < 8; i++) hex({n}[i]);' for n, _ in self.arrays]
        out += ['  hex(s.a); hex(s.b); hex(s.c); hex(s.d); hex(s.e); hex(s.f);', '  return 0;', '}']
        return '\n'.join(out) + '\n'

def main():
    first, count = int(sys.argv[1]), int(sys.argv[2])
    cpus = sys.argv[3:] or ['68000', '68020', '68040', '5206', '5208', '5475']
    bad = 0
    with tempfile.TemporaryDirectory() as tmp:
        run = lambda *c, **k: subprocess.run(c, capture_output=True, text=True, **k)
        for seed in range(first, first + count):
            cpu = cpus[seed % len(cpus)]
            opt = ['-O2', '-O1', '-Os', '-O0', '-O3'][seed // len(cpus) % 5]
            src = f'{tmp}/x.c'
            rt = f'{RT}/libclang_rt{"68000" if cpu[0] == "6" else "cf"}.a'
            open(src, 'w').write(Gen(seed).program())
            run('m68k-linux-gnu-as', f'-mcpu={cpu}', here + '/coldfire/start.S', '-o', f'{tmp}/s.o', check=True)
            common = [f'-mcpu={cpu}', '-msoft-float', '-w', '-ffreestanding']
            ref = run(HOSTCC, '-w', '-O1', '-fwrapv', '-fsigned-char', src, '-o', f'{tmp}/g')
            if ref.returncode: sys.exit(f'seed {seed}: host compiler fails: {ref.stderr[:300]}')
            res = run(BIN + '/clang', '--target=m68k-linux-gnu', *common, opt, '-fno-pic', '-Xclang',
                      '-mcmodel=large', '-mllvm', '-verify-machineinstrs', '-c', src, '-o', f'{tmp}/c.o')
            why = ''
            if res.returncode: why = 'compiler: ' + res.stderr[:200]
            else:
                run('m68k-linux-gnu-ld', f'{tmp}/s.o', f'{tmp}/c.o', rt, '-o', f'{tmp}/c', check=True)
                # QEMU 10.2.1 gets some shifts wrong when it optimizes a whole block.
                q = [QEMU, '-one-insn-per-tb', '-cpu', MODEL.get(cpu, 'm' + cpu)]
                try:
                    a = run(f'{tmp}/g', timeout=20); b = run(*q, f'{tmp}/c', timeout=20)
                    if (a.stdout, a.returncode) != (b.stdout, b.returncode): why = 'different result'
                except subprocess.TimeoutExpired: why = 'timeout'
            if why:
                bad += 1
                print(f'seed {seed} -mcpu={cpu} {opt}: {why}', flush=True)
                keep = env('KEEP')
                if keep: open(f'{keep}/{seed}.c', 'w').write(Gen(seed).program())
    print(f'{count} programs, {bad} failures')
main()
