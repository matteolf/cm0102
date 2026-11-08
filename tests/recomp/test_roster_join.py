"""Run the generated original join-club code with the live roster helpers.
Usage: python tests/recomp/test_roster_join.py <generated dir> <original exe> <work dir>
Other game services are stubs; this checks admission/membership, not contract creation.
"""
import re
import subprocess
import sys
from pathlib import Path
root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / 'tools/recomp'))
from pe import Image
gen, image, out = Path(sys.argv[1]), Image(sys.argv[2]), Path(sys.argv[3])
out.mkdir(parents=True, exist_ok=True)
s = (gen / 'fn_015.c').read_text()
fn = s[s.index('void o_0053bd10(void)'):s.index('void o_0053c190(void)')]
fixture = (root / 'tests/roster/test_roster_slots.c').read_text()
a = fixture.index('static void add(uint32_t id)')
b = fixture.index('\nint main(void)', a)
join = '''void o_0053bd10(void);
static void add(uint32_t id)
{
    Cpu saved=cpu;cpu.esp=0x900000;
    wr32(g_mem,cpu.esp,0x1234);
    uint32_t args[]={CLUB,staff(id),11,0,1,0};
    for(unsigned j=0;j<6;j++)wr32(g_mem,cpu.esp+4+4*j,args[j]);
    o_0053bd10();
    assert(cpu.esp==0x900004 && cpu.eax==1);
    assert(rd32(g_mem,staff(id)+0x39)==CLUB);
    assert(g_mem[staff(id)+0x3d]==11);
    cpu=saved;
}
'''
fixture = fixture[:a] + join + fixture[b:]
fixture = fixture.replace('assert(g_mem);', 'assert(g_mem);\n    memcpy(g_mem+0x53c14c,jump_table,sizeof jump_table);')
stubs='''
#undef RT_AFTER_CALL
#define RT_AFTER_CALL() ((void)0)
void rt_bad_jump(uint32_t a,uint32_t b){(void)a;(void)b;abort();}
void f_00600a50(void){cpu.eax=0;cpu.esp+=4;}
void f_00417c10(void){abort();}
void f_00944cff(void){abort();}void f_0090d130(void){abort();}
void f_00944c9f(void){abort();}void f_005e8290(void){abort();}
'''
table = image.read(0x53c14c, 16*4)
fixture=fixture.replace('static uint32_t staff(uint32_t id)',
    'static const unsigned char jump_table[]={'+','.join(map(str,table))+'};\nstatic uint32_t staff(uint32_t id)')
code=fixture+'\n'+stubs+fn
source=out/'roster_join.c';source.write_text(code)
exe=out/'roster_join'
subprocess.run(['cc','-O1','-I'+str(root/'src/recomp_rt'), str(source),
    str(root/'src/recomp_rt/win/roster_slots.c'),str(root/'src/recomp_rt/win/coach_slots.c'),str(root/'src/recomp_rt/win/scout_slots.c'),
    str(root/'src/recomp_rt/roster_rebuild.c'),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
print('Generated original join: 1000 signings, stale loan associations, additional free agent and rebuild passed')
