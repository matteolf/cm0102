"""Exercise the original 3.9.68 staff record reader/writer beyond 50 rows.

Usage: python3 tests/roster/test_original_serializer.py <cm0102.exe> [--sanitize]

Translates the actual functions at 0x54e630 and 0x54e720. The archive and stdio
transport calls are test doubles that copy bytes; this does not test the full
game save/load path, archive compression, contract saving or pointer-ID passes.
Requires the same Capstone Python binding and C compiler as the recompiler.
"""
import argparse
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "recomp"))

from analysis import Analyzer  # noqa: E402
from pe import Image  # noqa: E402
from translate import FunctionWriter  # noqa: E402


class LocalAnalyzer(Analyzer):
    def noreturn(self, address):
        # All callees are external test doubles. Do not analyse their bodies;
        # only the CRT exit calls end the reader's format-error path.
        return address in (0x945934, 0x945945)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("exe")
    parser.add_argument("--cc", default=os.environ.get("CC", "cc"))
    parser.add_argument("--sanitize", action="store_true")
    args = parser.parse_args()
    image = Image(args.exe)  # checks the complete original's SHA-256
    entries = {0x54e630, 0x54e720}
    known = {int(x, 16) for x in (ROOT / "tools/recomp/functions.txt").read_text().split()}
    analyzer = LocalAnalyzer(image, known)
    references = set()

    def name(address):
        references.add(address)
        return f"f_{address:08x}"

    bodies = []
    instructions = 0
    for address in sorted(entries):
        function = analyzer.function(address)
        if function.bad:
            raise RuntimeError(f"cannot decode {address:#x}: {function.bad}")
        writer = FunctionWriter(function, image, name)
        bodies.append(writer.write())
        if writer.unhandled:
            raise RuntimeError(f"unhandled instructions at {address:#x}: {writer.unhandled}")
        instructions += len(function.insns)
    io_calls = {0x932c30, 0x932e10, 0x945bfe, 0x945ce6}
    prototypes = "\n".join(f"void f_{a:08x}(void);" for a in sorted(references | entries))
    stubs = "\n".join(
        f'void f_{a:08x}(void) {{ fprintf(stderr, "unexpected original call {a:x}\\n"); abort(); }}'
        for a in sorted(references - entries - io_calls)
    )
    source = (
        '#include "rt.h"\n#include <stdio.h>\n#include <stdlib.h>\n#include <assert.h>\n'
        + prototypes + "\n" + "\n".join(bodies) + "\n" + stubs + "\n"
        + (ROOT / "tests/roster/original_serializer_driver.c").read_text()
    )
    with tempfile.TemporaryDirectory(prefix="roster-serializer-") as temp:
        folder = Path(temp)
        generated, binary = folder / "serializer.c", folder / "serializer_test"
        generated.write_text(source)
        command = [args.cc, "-std=c11", "-Wall", "-Wextra", "-Werror",
                   "-Wno-unused-parameter", "-Wno-unused-variable", "-Wno-unused-but-set-variable",
                   "-Wno-unused-label", "-I", str(ROOT / "src/recomp_rt"), str(generated), "-o", str(binary)]
        if args.sanitize:
            command += ["-g", "-fsanitize=address,undefined", "-fno-omit-frame-pointer"]
        subprocess.run(command, check=True)
        print(f"translated {instructions} original instructions", flush=True)
        subprocess.run([str(binary)], check=True)


if __name__ == "__main__":
    main()
