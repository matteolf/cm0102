"""Run the original scout-list synchronizer with all seven club scouts."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'tools/recomp'))
from pe import Image
from analysis import Analyzer
from translate import FunctionWriter

def main():
    image=Image(sys.argv[1]);known={int(x,16) for x in (ROOT/'tools/recomp/functions.txt').read_text().split()}
    refs=set()
    def name(a):
        refs.add(a);return f'f_{a:08x}'
    w=FunctionWriter(Analyzer(image,known).function(0x7f7270),image,name)
    body=w.write();assert not w.unhandled,w.unhandled
    source='#include "rt.h"\n'+'\n'.join(f'void f_{a:08x}(void);' for a in refs)+'\n'+body
    with tempfile.TemporaryDirectory(prefix='bosman-scouts-') as tmp:
        c=Path(tmp)/'sync.c';c.write_text(source);exe=Path(tmp)/'test'
        subprocess.run([os.environ.get('CC','cc'),'-std=gnu11','-O1','-g','-Wall','-Wextra','-Werror',
                        '-Wno-unused-label','-Wno-unused-variable','-fsanitize=address,undefined','-fno-omit-frame-pointer',
                        '-I',str(ROOT/'src/recomp_rt'),str(c),str(ROOT/'tests/training/test_scout_assignments.c'),'-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'),check=True)
if __name__=='__main__':main()
