"""Check coach patch sites against the real 3.9.68 input and compile their functions.

Usage: python tests/roster/check_coach_translation.py path/to/cm0102.exe [--cc gcc]
Requires the same Capstone dependency as the recompiler. No game assets needed.
This verifies translation and C syntax, not gameplay.
"""
import argparse
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/recomp"))
sys.setrecursionlimit(50000)
from analysis import Analyzer
from pe import Image
from coach_slots import INSNS
from translate import FunctionWriter, PATCHED


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe")
    parser.add_argument("--cc", default="cc")
    args = parser.parse_args()
    image = Image(args.exe)  # SHA256 is checked by Image.
    entries = [0x527240, 0x53B9A0, 0x53BD10, 0x53C190, 0x8CD450, 0x84A020,
               0x598370, 0x7AAEB0, 0x690890, 0x870700, 0x888260,
               0x889C30, 0x460590]
    known = {int(x, 16) for x in (ROOT / "tools/recomp/functions.txt").read_text().split()}
    analyzer = Analyzer(image, known | set(entries))
    bodies = []
    for entry in entries:
        function = analyzer.function(entry)
        writer = FunctionWriter(function, image, lambda a: f"f_{a:08x}")
        body = writer.write()
        if writer.unhandled:
            raise AssertionError(writer.unhandled)
        for site in set(function.insns) & INSNS.keys():
            insn = function.insns[site]
            assert f"{insn.mnemonic} {insn.op_str}" == INSNS[site][0]
            for label in re.findall(r"goto L_([0-9a-f]+)", INSNS[site][1]):
                assert int(label, 16) in function.insns, (hex(site), label)
                assert f"L_{label}:" in body, (hex(site), label)
        bodies.append(body)
    assert set(INSNS) <= PATCHED, set(INSNS) - PATCHED
    text = "\n".join(bodies)
    names = sorted(set(re.findall(r"\bf_[0-9a-f]{8}\b", text)))
    source = '#include "rt.h"\n' + "\n".join(f"void {n}(void);" for n in names) + "\n" + text
    with tempfile.TemporaryDirectory(prefix="bosman-coaches-") as tmp:
        path = Path(tmp) / "coaches-generated.c"
        path.write_text(source)
        subprocess.run([args.cc, "-std=gnu11", "-fsyntax-only", "-Werror=implicit-function-declaration",
                        "-I", str(ROOT / "src/recomp_rt"), str(path)], check=True)
    print(f"Coaches: {len(INSNS)} checked instructions; {len(entries)} translated functions compile.")


if __name__ == "__main__":
    main()
