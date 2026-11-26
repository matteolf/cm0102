"""Exercise checked original instruction hooks with the real preference runtime."""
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

image = Image(root / 'original/cm0102.exe')
analyzer = Analyzer(image)
blocks = ['#include "rt.h"', 'extern unsigned hook_zf;', 'void stop_hook(void);']
for address, name in ((0x6D5C21, 'speed_ctor_hook'), (0x719C4E, 'speed_copy_hook'),
                      (0x6B5686, 'speed_pause_hook'), (0x71A3D5, 'speed_choice_hook'),
                      (0x6D8BC7, 'speed_delay_hook')):
    insn = next(analyzer.md.disasm(image.read(address, 16), address, count=1))
    f = Function(address)
    f.insns = {address: insn}
    f.labels = f.tails = {address + insn.size}
    block = FunctionWriter(f, image, lambda a: 'stop_hook', own_name=name).write()
    blocks.append(block.replace('SYNC(); stop_hook(); return;', 'hook_zf = f_zf(F); SYNC(); stop_hook(); return;'))
blocks.append('void stop_hook(void) {}')
with tempfile.TemporaryDirectory(prefix='commentary-hooks-') as directory:
    generated = Path(directory) / 'hooks.c'
    generated.write_text('\n'.join(blocks))
    exe = Path(directory) / 'test'
    subprocess.run([os.environ.get('CC', 'cc'), '-O1', '-g', '-std=gnu11',
        '-fsanitize=address,undefined', '-DTEST_COMMENTARY_HOOKS',
        '-ffunction-sections', '-fdata-sections',
        '-Wl,-dead_strip' if sys.platform == 'darwin' else '-Wl,--gc-sections',
        '-I'+str(root/'src/recomp_rt'), '-I'+str(root/'src/recomp_rt/win'),
        str(root/'tests/match/test_match_preferences.c'), str(generated),
        str(root/'src/recomp_rt/win/commentary.c'), str(root/'src/recomp_rt/win/modern_subs.c'),
        str(root/'src/recomp_rt/win/options.c'), str(root/'src/recomp_rt/host/posix.c'),
        '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
