"""Reproduce Database.cpp 6424 with the actual pointer/ID conversion blocks.
Not a full save archive test: this isolates the staff non-player reference.
Usage: python check_dormant_save_links.py <generated-dir> <output-dir>
"""
from pathlib import Path
import subprocess,sys
root=Path(__file__).resolve().parents[2];gen,out=map(Path,sys.argv[1:]);out.mkdir(parents=True,exist_ok=True)
s=(gen/'fn_014.c').read_text()
def block(start,end):
 a=s.index('    /* '+start+':');b=s.index('    /* '+end+':',a)
 text=s[a:b]
 # The last label belongs to the following instruction, excluded from the slice.
 return text.rsplit('\nL_',1)[0] if text.rstrip().endswith(':') else text
pre='''#include "rt.h"
#include "win/historical_capacity.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;uint32_t rt_historical_spare,rt_historical_kept;
static unsigned errors,line;
#undef RT_AFTER_CALL
#define RT_AFTER_CALL() ((void)0)
void f_00944c9f(void){cpu.esp+=4;}
void f_00944cff(void){cpu.esp+=4;}
void f_0090d130(void){line=rd32(g_mem,cpu.esp+12);cpu.esp+=4;}
void f_005e8290(void){assert(line==6424);errors++;cpu.esp+=4;}
'''
vars='''uint8_t *const M=g_mem;uint32_t eax=0,ecx=0,edx=0,ebx=0,esp=0x800000,ebp=0,esi=0,edi=0;
const uint32_t esp0=esp;uint32_t ad=0,t0=0,t1=0,t2=0,t3=0;uint64_t q0=0;double d0=0;Flags F={K_RAW|SZ4,0,0,2,0};\n'''
code=pre+'static void write_link(unsigned row){'+vars+'eax=row*110;\n'+block('52e50a','52e523')+'}\n'
code+='static void read_link(unsigned row){'+vars+'esi=row*110;\n'+block('532983','532a34')+'L_532a34:; }\n'
code+='''
int main(void){
 g_mem=calloc(1,0x1000000);assert(g_mem);enum{STAFF=0x10000,NPC=0x20000};
 wr32(g_mem,0xae23bc,STAFF);wr32(g_mem,0xae2364,3);wr32(g_mem,0xae23c0,NPC);wr32(g_mem,0xae2368,1);
 for(unsigned i=0;i<3;i++)wr32(g_mem,STAFF+110*i,i);
 /* A historical blank retains a backing row whose old ID is out of range. */
 wr32(g_mem,NPC+68,99);g_mem[STAFF+0x5f]=6;g_mem[STAFF+0x6d]=0xbd;wr32(g_mem,STAFF+0x69,NPC+68);
 write_link(0);read_link(0);assert(errors==1 && line==6424);
 wr32(g_mem,STAFF+0x69,NPC+68);errors=0;
 wr32(g_mem,STAFF+110+0x69,NPC);g_mem[STAFF+110+0x5f]=1;
 wr32(g_mem,STAFF+220+0x69,NPC+68);g_mem[STAFF+220+0x5f]=6; /* not an intake slot */
 assert(historical_capacity_detach_unused()==1);
 write_link(0);read_link(0);assert(!errors && !rd32(g_mem,STAFF+0x69));
 write_link(1);read_link(1);assert(!errors && rd32(g_mem,STAFF+110+0x69)==NPC);
 write_link(2);read_link(2);assert(errors==1); /* unrelated errors are not hidden */
 free(g_mem);puts("Original save/load link passes reproduce 6424, preserve real staff, and round-trip cleared historical blanks without masking other invalid links");
}
'''
p=out/'dormant_save_links.c';p.write_text(code);exe=out/'dormant_save_links'
subprocess.run(['cc','-O1','-I'+str(root/'src/recomp_rt'),str(p),str(root/'src/recomp_rt/win/historical_capacity.c'),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
