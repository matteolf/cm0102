"""Run the original general squad renderer with mocked UI/data services.

The actual 0x456900 rendering loop and LLIST getters execute. The fixture starts
at the general-view layout after the original query and ends before teardown.
This checks emitted original cells, not a full Windows visual game test.
"""
import os
from pathlib import Path
import re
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
 analyzer=Analyzer(image,known); refs=set();bodies=[]
 def name(a):
  refs.add(a);return f"f_{a:08x}"
 for a in (0x456900,0x68d2e0,0x68d1b0):
  writer=FunctionWriter(analyzer.function(a),image,name,own_name=f"f_{a:08x}")
  body=writer.write();assert not writer.unhandled,writer.unhandled
  if a==0x456900:
   body=body.replace('L_456900:', 'goto L_fixture_layout;\nL_456900:')
   body=body.replace('/* 4599fd:', 'L_fixture_layout: /* 4599fd:')
   body=body.replace('L_45cafb:', 'L_45cafb: SYNC(); return;')
  bodies.append(body)
 # All renderer calls except the linked-list getters are explicit fixture doubles.
 stubs=[]
 for a in refs-{0x456900,0x68d2e0,0x68d1b0}:
  returns={int(i.op_str or '0',0) for i in analyzer.function(a).insns.values() if i.mnemonic=='ret'}
  cleanup=next(iter(returns)) if len(returns)==1 else 0
  stubs.append(f"void f_{a:08x}(void) {{ fixture_call({a}u, {cleanup}u); }}")
 source='#include "rt.h"\nvoid fixture_call(uint32_t,uint32_t);\n'+'\n'.join(f'void f_{a:08x}(void);' for a in refs)+'\n'+'\n'.join(bodies+stubs)
 with tempfile.TemporaryDirectory(prefix='bosman-original-squad-') as tmp:
  c=Path(tmp)/'squad.c';c.write_text(source);exe=Path(tmp)/'test'
  subprocess.run([os.environ.get('CC','cc'),'-std=gnu11','-O0','-g0','-Wall','-Wextra','-Werror',
   '-Wno-unused-label','-Wno-unused-variable','-fsanitize=address,undefined','-fno-omit-frame-pointer',
   '-I',str(ROOT/'src/recomp_rt'),'-I',str(ROOT/'src/recomp_rt/win'),str(c),
   str(ROOT/'tests/training/test_squad_original.c'),str(ROOT/'src/recomp_rt/win/squad_three.c'),'-lm','-o',str(exe)],check=True)
  subprocess.run([str(exe)],env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'),check=True)
if __name__=='__main__':main()
