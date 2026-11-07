"""Translate and execute the original mutation functions with roster slot patches.

Requires Capstone, a C compiler and the exact original 3.9.68 as --exe. Generated
files live under --out; no original bytes or generated game code are committed.
"""
import argparse
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/recomp"))
from pe import Image
from analysis import Analyzer
from translate import FunctionWriter, INSNS
from roster_slots import INSNS as ROSTER_INSNS
from coach_slots import INSNS as COACH_INSNS
from scout_slots import INSNS as SCOUT_INSNS
from capstone import Cs, CS_ARCH_X86, CS_MODE_32


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", required=True)
    ap.add_argument("--out", required=True)
    args = ap.parse_args()
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    image = Image(args.exe)
    md = Cs(CS_ARCH_X86, CS_MODE_32)
    for address, (expected, _) in (ROSTER_INSNS | COACH_INSNS | SCOUT_INSNS).items():
        insn = next(md.disasm(image.read(address, 16), address, count=1))
        got = (insn.mnemonic + " " + insn.op_str).strip()
        if got != expected:
            raise SystemExit(f"roster site {address:#x}: {got!r} != {expected!r}")
    INSNS.update(ROSTER_INSNS)
    known = {int(x, 16) for x in (ROOT / "tools/recomp/functions.txt").read_text().split()}
    analyzer = Analyzer(image, known)
    refs = set()

    def name(address):
        refs.add(address)
        return f"f_{address:08x}"

    bodies = []
    for address in (0x417C10, 0x53B9A0, 0x53BD10, 0x53C190, 0x600E90):
        writer = FunctionWriter(analyzer.function(address), image, name,
                                own_name="o_00600e90" if address == 0x600E90 else None)
        bodies.append(writer.write())
        if writer.unhandled:
            raise SystemExit(f"unhandled instructions of {address:#x}: {writer.unhandled}")
    head = ['#include "rt.h"',
            'uint32_t rt_club_roster_data(uint32_t,uint32_t);',
            'uint32_t rt_club_roster_capacity(uint32_t);',
            'void rt_club_roster_write(uint32_t,uint32_t,uint32_t);']
    head += [f"void f_{address:08x}(void);" for address in sorted(refs)]
    # The original switches use tables embedded in .text. Generated instructions
    # still read their guest addresses, so load the exact table bytes too.
    tables = ["void init_original_tables(void) {"]
    for address, size in ((0x53BCC8, 60), (0x53C14C, 64), (0x53C54C, 64)):
        encoded = ",".join(str(b) for b in image.read(address, size))
        tables.append(f"    {{ const uint8_t b[] = {{{encoded}}}; memcpy(g_mem + {address}u, b, sizeof b); }}")
    tables.append("}")
    generated = out / "translated_mutations.c"
    generated.write_text("\n".join(head + tables + bodies))
    program = out / "translated_mutations_test"
    subprocess.run([os.environ.get("CC", "cc"), "-std=c11", "-O1", "-g", "-Wall", "-Wextra", "-Werror",
                    "-Wno-unused-label", "-Wno-unused-variable", "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
                    "-I", str(ROOT / "src/recomp_rt"), str(generated),
                    str(ROOT / "tests/roster/translated_mutations_driver.c"),
                    str(ROOT / "src/recomp_rt/win/coach_slots.c"),
                    str(ROOT / "src/recomp_rt/win/scout_slots.c"),
                    str(ROOT / "src/recomp_rt/win/coach_readers.c"), "-o", str(program)], check=True)
    env = dict(os.environ)
    # LeakSanitizer cannot run under the executor's ptrace environment.
    env["ASAN_OPTIONS"] = "detect_leaks=0"
    subprocess.run([str(program)], env=env, check=True)
    print(f"all {len(ROSTER_INSNS)} roster and {len(COACH_INSNS)} coach and {len(SCOUT_INSNS)} scout instruction sites matched the original")


if __name__ == "__main__":
    main()
