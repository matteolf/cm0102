"""Exercise the actual original and patched shortlist predicate.
Usage: python tests/recomp/test_dormant_shortlists.py <generated dir> <original exe> <work dir>
"""
import sys
import subprocess
from pathlib import Path
root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root/'tools/recomp'))
from widescreen import INSNS
from pe import Image
gen, image, out = Path(sys.argv[1]), Image(sys.argv[2]), Path(sys.argv[3])
out.mkdir(parents=True, exist_ok=True)
s = (gen/'fn_058.c').read_text()
fn = s[s.index('void f_00844300(void)'):s.index('void f_00844540(void)')]
a = fn.index('    /* 84431a:')
b = fn.index('    /* 84431d:', a)
original = fn[:a] + '    eax=R32(esi+0x61u);\n' + fn[b:]
patched = fn[:a] + '    '+INSNS[0x84431A][1]+'\n' + fn[b:]
pre = '''#include "rt.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#undef RT_AFTER_CALL
#define RT_AFTER_CALL() ((void)0)
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
void rt_bad_jump(uint32_t a,uint32_t b){(void)a;(void)b;abort();}
void f_00600a50(void){cpu.eax=0;cpu.esp+=4;}
void f_00944cff(void){abort();}void f_0090d130(void){abort();}
void f_00944c9f(void){abort();}void f_005e8290(void){abort();}
'''
code = pre+original.replace('f_00844300','original')+patched.replace('f_00844300','patched')
table = image.read(0x8444f4, 16*4)
code += 'static const unsigned char jump_table[]={'+','.join(map(str,table))+'};\n'
code += '''
int main(void){
 enum{SIZE=0xc00000,STAFF=0x10000,PLAYER=0x20000,STACK=0x30000};
 g_mem=calloc(1,SIZE);uint8_t *before=malloc(SIZE),*want=malloc(SIZE);
 memcpy(g_mem+0x8444f4,jump_table,sizeof jump_table);wr32(g_mem,0xae2364,1000);
 unsigned checked=0,removed=0;
 for(unsigned variant=0;variant<6;variant++)for(unsigned role=0;role<16;role++)for(unsigned ability=0;ability<=20;ability+=5){
  memset(g_mem+STAFF,0,110);memset(g_mem+PLAYER,ability,70);
  wr32(g_mem,STAFF,1);g_mem[STAFF+0x5f]=6;g_mem[STAFF+0x6d]=0xbd;
  wr32(g_mem,STAFF+0x69,0x40000); /* reserved non-player backing record */
  if(variant==1)g_mem[STAFF+0x6d]=0;
  if(variant==2)g_mem[STAFF+0x5f]=3;
  if(variant==3)wr32(g_mem,STAFF+0x39,0x50000);
  if(variant==4){wr32(g_mem,STAFF+0x61,PLAYER);g_mem[STAFF+0x5f]=2;g_mem[STAFF+0x6d]=0;}
  if(variant==5)wr32(g_mem,STAFF+0x69,0);
  memset(&cpu,0,sizeof cpu);cpu.esp=STACK;cpu.eax=0x12345678;cpu.edx=0xabcdef01;
  cpu.esi=0x11223344;cpu.ecx=0x66778899;
  wr32(g_mem,STACK,0x1234);wr32(g_mem,STACK+4,STAFF);wr32(g_mem,STACK+8,role);
  Cpu input=cpu;memcpy(before,g_mem,SIZE);original();Cpu expected=cpu;memcpy(want,g_mem,SIZE);
  cpu=input;memcpy(g_mem,before,SIZE);patched();assert(cpu.esp==STACK+12);assert(cpu.esi==input.esi);
  if(variant==0 || variant==5){
   assert(!(cpu.eax&255));
   if(variant==0 && role==15){assert(expected.eax&255);removed++;}
  }else{
   assert(!memcmp(&cpu,&expected,sizeof cpu));assert(!memcmp(g_mem,want,SIZE));
  }
  checked++;
 }
 printf("%u predicate cases passed; %u formerly accepted dormant candidates rejected; active records identical\\n",checked,removed);
}
'''
source=out/'dormant_shortlists.c';source.write_text(code)
exe=out/'dormant_shortlists'
subprocess.run(['cc','-O1','-I'+str(root/'src/recomp_rt'),str(source),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
