"""Differential check of the actual translated 0x84bbb6 sort block."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / 'tools/recomp'))
from pe import Image
from analysis import Analyzer, Function
from translate import FunctionWriter
from widescreen import INSNS

image = Image(root / 'original/cm0102.exe')
whole = Analyzer(image).function(0x84B940)
f = Function(0x84BBB6)
f.insns = {a: i for a, i in whole.insns.items() if 0x84BBB6 <= a < 0x84BC4A}
f.labels = {a for a in whole.labels if 0x84BBB6 <= a <= 0x84BC4A}
f.tails = {0x84BC4A}
names = lambda a: 'stop_sort' if a == 0x84BC4A else f'f_{a:08x}'
patch = INSNS.pop(0x84BBB6)
try:
    original = FunctionWriter(f, image, names, own_name='original_sort').write()
finally:
    INSNS[0x84BBB6] = patch
patched = FunctionWriter(f, image, names, own_name='patched_sort').write()
with tempfile.TemporaryDirectory(prefix='june-sort-') as directory:
    generated = Path(directory) / 'blocks.c'
    generated.write_text('#include "rt.h"\nvoid stop_sort(void);\n' + original + patched)
    exe = Path(directory) / 'test'
    subprocess.run([os.environ.get('CC', 'cc'), '-O1', '-std=gnu11',
        '-ffunction-sections', '-fdata-sections',
        '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections',
        '-I'+str(root/'src/recomp_rt'), '-I'+str(root/'src/recomp_rt/win'),
        str(root/'tests/seasons/test_june_sort.c'), str(generated),
        str(root/'src/recomp_rt/win/season_performance.c'), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
