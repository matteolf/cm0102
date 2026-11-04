"""Run the original coach-update and training-rating code with native extensions.

Transport/club lookup and raw-attribute lookup are doubles. The original five
category formulas and workload calculations execute, including original x87
translation. This is not a full game test.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"tools/recomp"))
sys.setrecursionlimit(50000)
from pe import Image
from analysis import Analyzer
from translate import FunctionWriter

def main():
    image=Image(sys.argv[1]);known={int(x,16) for x in (ROOT/"tools/recomp/functions.txt").read_text().split()}
    analyzer=Analyzer(image,known);refs=set();bodies=[]
    def name(a):
        refs.add(a);return f"f_{a:08x}"
    for a in (0x8b2880,0x8b23b0,0x8b41d0):
        w=FunctionWriter(analyzer.function(a),image,name,own_name=f"o_{a:08x}")
        bodies.append(w.write());assert not w.unhandled,w.unhandled
    initial=['void init_training_tables(void) {']
    for at,n in ((0x8b2bc0,20),(0x970400,8)):
        initial.append('{ const uint8_t b[]={'+','.join(str(x) for x in image.read(at,n))+'}; memcpy(g_mem+'+str(at)+'u,b,sizeof b); }')
    initial.append('}')
    source='#include "rt.h"\n'+'\n'.join(f'void f_{a:08x}(void);' for a in refs)+'\n'+'\n'.join(bodies+initial)
    with tempfile.TemporaryDirectory(prefix='bosman-coach-training-') as tmp:
        c=Path(tmp)/'coaches.c';c.write_text(source);exe=Path(tmp)/'test'
        subprocess.run([os.environ.get('CC','cc'),'-std=gnu11','-O1','-g','-Wall','-Wextra','-Werror',
                        '-Wno-unused-label','-Wno-unused-variable','-fsanitize=address,undefined','-fno-omit-frame-pointer',
                        '-I',str(ROOT/'src/recomp_rt'),str(c),str(ROOT/'tests/training/test_training_coaches.c'),
                        str(ROOT/'src/recomp_rt/win/training_coaches.c'),str(ROOT/'src/recomp_rt/win/training_assignments.c'),
                        '-lm','-o',str(exe)],check=True)
        subprocess.run([str(exe)],env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'),check=True)
if __name__=='__main__':main()
