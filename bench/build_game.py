#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
"""Build an Atari ST game with gcc or with our clang, outside the game's folder.

usage: build_game.py <game folder> <gcc|clang> <output folder> [extra compiler flags...]

The sources and flags come from build_atari/compile_commands.json of the game.
GCC68K (folder with m68k-linux-gnu-*) selects the gcc, CLANG the clang binary and
RT68000 the runtime library. RAM_LENGTH replaces the size of the RAM region in
the linker script, to run a build that is too large for the real one. Everything is assembled and linked with binutils.
"""
import concurrent.futures as cf, json, os, pathlib, re, shlex, subprocess, sys

root = pathlib.Path(__file__).resolve().parent.parent
game, kind, out = pathlib.Path(sys.argv[1]).resolve(), sys.argv[2], pathlib.Path(sys.argv[3]).resolve()
extra = sys.argv[4:]
gccdir = os.environ.get("GCC68K", "")
tool = lambda n: os.path.join(gccdir, "m68k-linux-gnu-" + n)
clang = os.environ.get("CLANG", str(root / "install/bin/clang"))
rt = os.environ.get("RT68000", str(root / "install/lib/m68k/libclang_rt68000.a"))
out.mkdir(parents=True, exist_ok=True)

GCC_ONLY = ("-m68000", "-mtune=68000", "-fno-store-merging", "-fdisable-tree-bswap",
            "-fno-tree-loop-distribute-patterns", "-DOPTIMIZED_GCC", "-g")
CLANG_FLAGS = ["--target=m68k-linux-gnu", "-mcpu=68000", "-fno-pic", "-Xclang", "-mcmodel=large",
               "-ffreestanding", "-w", "-fdata-sections"]


def run(cmd):
    p = subprocess.run([str(c) for c in cmd], capture_output=True, text=True)
    if p.returncode:
        sys.exit("FAILED: " + shlex.join(map(str, cmd))[:400] + "\n" + p.stderr[:3000])


def compile_one(entry):
    args = entry.get("arguments") or shlex.split(entry["command"])
    src = pathlib.Path(entry["file"])
    obj = out / (src.name + ".o")
    while not args[0].endswith("gcc"):  # ccache
        args = args[1:]
    flags, skip = [], False
    for a in args[1:]:
        if skip or a in ("-c", str(src)):
            skip = False
        elif a == "-o":
            skip = True
        elif a != "-g":
            flags.append(a)
    if src.suffix == ".s" or kind == "gcc":
        run([tool("gcc"), *flags, *([] if src.suffix == ".s" else extra), "-c", src, "-o", obj])
    else:
        flags = [f for f in flags if f not in GCC_ONLY]
        cmd = [clang, *flags, *CLANG_FLAGS, "-include", root / "bench/clang_compat.h", *extra, "-c", src, "-o", obj]
        run(cmd)
    return obj


entries = json.load(open(game / "build_atari/compile_commands.json"))
name = next(p.stem for p in (game / "build_atari").glob("*.elf") if p.stem != "bootloader")
with cf.ThreadPoolExecutor(8) as ex:
    objs = list(ex.map(compile_one, entries))
if kind == "clang":
    run([tool("gcc"), "-m68000", "-c", root / "bench/setjmp.S", "-o", out / "setjmp.o"])
    objs.append(out / "setjmp.o")
    # Phoenix has a __mulsi3 that returns a wrong sign. gcc never calls it, clang does:
    # let the one of our runtime win.
    for o in objs:
        run([tool("objcopy"), *(f"--weaken-symbol=__{f}si3" for f in ("mul", "div", "udiv", "mod", "umod")), o])
    run([tool("gcc"), "-m68000", "-c", root / "runtime/int68000.S", "-o", out / "int68000.o"])
    objs.append(out / "int68000.o")
script = game / "src/atari_st/st.ld"
if "RAM_LENGTH" in os.environ:
    text = re.sub(r"(ORIGIN = 0x8000, LENGTH = )[^\n]*", lambda m: m[1] + os.environ["RAM_LENGTH"], script.read_text())
    script = out / "st.ld"
    script.write_text(text)
elf = out / (name + ".elf")
run([tool("gcc"), "-m68000", *objs, f"-Wl,-Map={out / (name + '.map')}", "-Wl,--gc-sections", "-Wl,-e,_start",
     "-nostartfiles", "-nodefaultlibs", "-nostdlib", "-static", f"-T{script}",
     *([rt] if kind == "clang" else ["-lgcc"]), "-o", elf])
run([tool("objcopy"), "-O", "binary", elf, out / (name + ".bin")])
run([tool("as"), "-m68000", game / "src/atari_st/prg_loader.s", "-o", out / "prg_loader.o"])
run([tool("objcopy"), "-O", "binary", "-j", ".text", out / "prg_loader.o", out / "prg_loader.bin"])
run([sys.executable, "-B", game / "tools/bin2prg.py", out / "prg_loader.bin", out / (name + ".bin"), out / (name + ".prg")])
print(out / (name + ".prg"))
