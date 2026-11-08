"""Compare the original 64-pass language loop with the dormant-slot shortcut.
Usage: python tests/recomp/test_dormant_languages.py <generated C directory> <work directory>
Compiles actual generated instructions and the real native-language getter;
compares all guest memory and integer registers, including stack scratch bytes.
"""
import sys
import subprocess
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'tools/recomp'))
from widescreen import INSNS
root = Path(__file__).resolve().parents[2]
gen, out = map(Path, sys.argv[1:])
out.mkdir(parents=True, exist_ok=True)
a = (gen / 'fn_048.c').read_text()
b = (gen / 'fn_049.c').read_text()
getter = b[b.index('void f_007c6930(void)'):b.index('void f_007c6a30(void)')]
loop = a[a.index('L_7c00fe:'):a.index('L_7c0174:')]
# Accept generated input both before and after the new patch.
start = loop.index('    /* 7c0108:')
end = loop.index('    /* 7c010d:', start)
original = loop[:start] + '    W8(esp + 0x2cu, 1u);\n' + loop[end:]
patched = loop[:start] + '    ' + INSNS[0x7C0108][1] + '\n' + loop[end:]
pre = '''#include "rt.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#undef RT_AFTER_CALL
#define RT_AFTER_CALL() ((void)0)
Cpu cpu; uint8_t *g_mem; int rt_unwinding;
static unsigned calls;
void f_007c6a30(void){abort();}
'''
# Count calls while retaining every instruction in the actual getter.
getter = getter.replace('    uint8_t *const M = g_mem;', '    calls++;\n    uint8_t *const M = g_mem;', 1)
setup = '''uint8_t *const M=g_mem;
uint32_t eax=cpu.eax,ecx=cpu.ecx,edx=cpu.edx,ebx=cpu.ebx,esp=cpu.esp,ebp=cpu.ebp,esi=cpu.esi,edi=cpu.edi;
uint32_t ad,t0,t1,t2,t3;uint64_t q0;Flags F={K_RAW|SZ4,0,0,2,0};
'''
code = pre + getter
for name, body in [('original', original), ('patched', patched)]:
    code += 'static void '+name+'(void){\n'+setup+body+'SYNC();}\n'
code += 'static void guard_only(void){ uint8_t *M=g_mem;uint32_t esp=0x8000,esi=0x1000;' + INSNS[0x7C0108][1] + '}\n'
code += '''
int main(void){
 enum{SIZE=0x10000,STAFF=0x1000,STACK=0x8000};
 uint8_t *before=malloc(SIZE),*want=malloc(SIZE);g_mem=malloc(SIZE);
 for(unsigned test=0;test<256;test++){
  memset(g_mem,0xa5,SIZE);memset(g_mem+STAFF,0,110);
  g_mem[STAFF+0x5f]=6;g_mem[STAFF+0x6d]=0xbd;
  /* Every disqualifying field must retain the full loop. */
  unsigned variant=test%5;
  if(variant==1)g_mem[STAFF+0x6d]=0;
  if(variant==2)g_mem[STAFF+0x5f]=2;
  if(variant==3)wr32(g_mem,STAFF+0x39,0x2000);
  if(variant==4)wr32(g_mem,STAFF+0x61,0x3000);
  g_mem[STAFF+0x56]=(uint8_t)test;
  memset(&cpu,0,sizeof cpu);cpu.eax=0xdead1234;cpu.ecx=test*0x1234567u;
  cpu.ebx=0x12345678;cpu.edx=0xabcdef01;cpu.esp=STACK;cpu.ebp=0x4000;cpu.esi=STAFF;cpu.edi=0x44444444;
  Cpu input=cpu;memcpy(before,g_mem,SIZE);calls=0;original();
  Cpu expected=cpu;assert(calls==64);memcpy(want,g_mem,SIZE);
  cpu=input;memcpy(g_mem,before,SIZE);calls=0;patched();
  assert(calls==(variant==0?1:64));
  assert(!memcmp(&cpu,&expected,sizeof cpu));assert(!memcmp(g_mem,want,SIZE));
 }
 memset(g_mem+STAFF,0,110);g_mem[STAFF+0x5f]=6;g_mem[STAFF+0x6d]=0xbd;
 wr32(g_mem,STAFF+0x1a,0x2000);guard_only();assert(g_mem[STACK+0x2c]==1);
 puts("256 language-loop cases: identical registers and all memory; dormant slots use 1 rather than 64 calls");
}
'''
source = out / 'dormant_languages.c'
source.write_text(code)
exe = out / 'dormant_languages'
subprocess.run(['cc','-O1','-I'+str(root/'src/recomp_rt'),str(source),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
