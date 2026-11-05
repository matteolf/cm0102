"""Exercise the squad renderer with the original executable's list methods.

Other UI callbacks are doubles; this is not a full Windows game test.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/recomp"))
from pe import Image
from analysis import Analyzer
from translate import FunctionWriter


def main():
    image = Image(sys.argv[1])
    known = {int(x, 16) for x in (ROOT / "tools/recomp/functions.txt").read_text().split()}
    analyzer = Analyzer(image, known)
    bodies = []
    for address in (0x68d2e0, 0x68d1b0):
        writer = FunctionWriter(analyzer.function(address), image,
                                lambda a: f"f_{a:08x}", own_name=f"f_{address:08x}")
        bodies.append(writer.write())
        assert not writer.unhandled, writer.unhandled
    with tempfile.TemporaryDirectory(prefix="bosman-squad-list-") as tmp:
        source = Path(tmp) / "list.c"
        source.write_text('#include "rt.h"\n' + '\n'.join(bodies))
        exe = Path(tmp) / "test"
        subprocess.run([
            os.environ.get("CC", "cc"), "-std=gnu11", "-O1", "-g",
            "-Wall", "-Wextra", "-Werror", "-Wno-unused-label", "-Wno-unused-variable",
            "-DSQUAD_THREE_ORIGINAL_LIST", "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
            "-I", str(ROOT / "src/recomp_rt"), "-I", str(ROOT / "src/recomp_rt/win"),
            str(source), str(ROOT / "tests/training/test_squad_three.c"),
            str(ROOT / "src/recomp_rt/win/squad_three.c"), "-o", str(exe),
        ], check=True)
        subprocess.run([str(exe)], env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"), check=True)


if __name__ == "__main__":
    main()
