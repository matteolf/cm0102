"""Execute actual translated training query/commit/setter code with extended rows."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/recomp"))
sys.setrecursionlimit(50000)
from pe import Image
from analysis import Analyzer
from translate import FunctionWriter
from training_slots import INSNS

def main():
    image = Image(sys.argv[1])
    known = {int(x,16) for x in (ROOT/"tools/recomp/functions.txt").read_text().split()}
    analyzer = Analyzer(image, known)
    for a,(expected,_) in INSNS.items():
        i=analyzer.decode(a)
        assert f"{i.mnemonic} {i.op_str}"==expected
    refs=set()
    def name(a):
        refs.add(a)
        return f"f_{a:08x}"
    bodies=[]
    for a in (0x8b5000,0x8b0b40,0x8b2250):
        w=FunctionWriter(analyzer.function(a),image,name)
        bodies.append(w.write())
        assert not w.unhandled,w.unhandled
    source='#include "rt.h"\n'+'\n'.join(f'void f_{a:08x}(void);' for a in refs)+'\n'+'\n'.join(bodies)
    with tempfile.TemporaryDirectory(prefix="bosman-training-") as tmp:
        c=Path(tmp)/"training.c";c.write_text(source)
        exe=Path(tmp)/"training_test"
        subprocess.run([os.environ.get("CC","cc"),"-std=gnu11","-O1","-g","-Wall","-Wextra","-Werror",
                        "-Wno-unused-label","-Wno-unused-variable","-fsanitize=address,undefined","-fno-omit-frame-pointer",
                        "-I",str(ROOT/"src/recomp_rt"),str(c),str(ROOT/"tests/training/test_training_players.c"),
                        str(ROOT/"src/recomp_rt/win/training_players.c"),str(ROOT/"src/recomp_rt/win/club_teams.c"),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],env=dict(os.environ,ASAN_OPTIONS="detect_leaks=0"),check=True)
if __name__=="__main__":main()
