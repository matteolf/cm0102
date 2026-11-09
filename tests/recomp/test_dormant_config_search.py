"""Run CM's complete configuration person search against reserved intake rows.
Usage: python test_dormant_config_search.py <generated-dir> <original-exe> <out>
"""
from pathlib import Path
import re,sys,subprocess
root=Path(__file__).resolve().parents[2];sys.path.insert(0,str(root/'tools/recomp'))
from pe import Image
from widescreen import INSNS
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
gen,exe,out=Path(sys.argv[1]),Image(sys.argv[2]),Path(sys.argv[3]);out.mkdir(parents=True,exist_ok=True)
cs=Cs(CS_ARCH_X86,CS_MODE_32);pc=0x7a52fe
i=next(cs.disasm(exe.read(pc,16),pc));assert f'{i.mnemonic} {i.op_str}'==INSNS[pc][0]
for p in gen.glob('fn_*.c'):
 s=p.read_text();m=re.search(r'void f_007a50f0\(void\)\n\{',s)
 if m:body=s[m.start():s.find('\nvoid ',m.end())];break
else:raise AssertionError('search not generated')
a=body.index('    /* 7a52fe:');b=body.index('    /* 7a5302:',a)
original=body[:a]+'    ecx=R32(esp+0x14u);\n'+body[b:]
patched=body[:a]+'    '+INSNS[pc][1]+'\n'+body[b:]
pre='''#include "rt.h"
#include "historical_capacity.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <strings.h>
Cpu cpu;Fpu fpu;uint8_t *g_mem;int rt_unwinding;
uint32_t rt_historical_spare,rt_historical_kept;
#undef RT_AFTER_CALL
#define RT_AFTER_CALL() ((void)0)
void rt_bad_jump(uint32_t a,uint32_t b){abort();}
void f_00545880(void){abort();}
void f_00946fa0(void){cpu.eax=strncasecmp((char*)g_mem+rt_arg(0),(char*)g_mem+rt_arg(1),rt_arg(2));cpu.esp+=4;}
'''
code=pre+original.replace('void f_007a50f0','void original')+patched.replace('void f_007a50f0','void patched')+'''
enum {STAFF=0x10000,STACK=0x30000,FIRST=0x40000,LAST=0x40100};
static void init(void){
 memset(g_mem,0,0x1000000);cpu=(Cpu){.esp=STACK,.ebx=31,.esi=37,.edi=41,.ebp=43};
 wr32(g_mem,0xae23bc,STAFF);wr32(g_mem,0xae2364,2);
 g_mem[STAFF+0x5f]=6;g_mem[STAFF+0x6d]=0xbd;
 wr32(g_mem,STAFF+110,1);wr32(g_mem,STAFF+114,FIRST);wr32(g_mem,STAFF+118,LAST);
 strcpy((char*)g_mem+FIRST,"Walter");strcpy((char*)g_mem+LAST,"Samuel");
 wr32(g_mem,STACK+4,FIRST);wr32(g_mem,STACK+8,0x40200);wr32(g_mem,STACK+12,LAST);
}
int main(void){
 g_mem=malloc(0x1000000);assert(g_mem);
 init();original();assert(cpu.eax==STAFF);
 init();patched();assert(cpu.eax==STAFF+110);assert(cpu.esp==STACK+4 && cpu.ebx==31 && cpu.esi==37 && cpu.edi==41 && cpu.ebp==43);
 init();strcpy((char*)g_mem+LAST,"Absent");wr32(g_mem,STAFF+118,FIRST);patched();assert(!cpu.eax);
 init();wr32(g_mem,STAFF+4,FIRST);wr32(g_mem,STAFF+8,LAST);g_mem[STAFF+0x6d]=0;patched();assert(cpu.eax==STAFF);
 free(g_mem);puts("Configuration search skips reserved identities, finds live people and retains native ABI");
}
'''
src=out/'config_search.c';src.write_text(code);binary=out/'config_search'
subprocess.run(['cc','-O1','-fwrapv','-fno-strict-aliasing','-I',str(root/'src/recomp_rt'),'-I',str(root/'src/recomp_rt/win'),str(src),str(root/'src/recomp_rt/win/historical_capacity.c'),'-lm','-o',str(binary)],check=True)
subprocess.run([str(binary)],check=True)
