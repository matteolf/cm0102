"""Exercise the full original initialization function with the dormant-row guard.
Game services are deterministic stubs; this tests the guard/ABI and unchanged
non-placeholder paths, not the complete game's initialization algorithms.
Usage: python test_dormant_initialization.py <generated-dir> <original-exe> <out>
"""
from pathlib import Path
import re,sys,subprocess
root=Path(__file__).resolve().parents[2];sys.path.insert(0,str(root/'tools/recomp'))
from pe import Image
from widescreen import INSNS
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
gen,image,out=Path(sys.argv[1]),Image(sys.argv[2]),Path(sys.argv[3]);out.mkdir(parents=True,exist_ok=True)
s=(gen/'fn_014.c').read_text();a=s.index('void f_00535a80(void)');b=s.index('void f_00538bc0(void)',a);fn=s[a:b]
a=fn.index('    /* 535ba7:');b=fn.index('    /* 535bab:',a)
original=fn[:a]+'    ebp=R32(esp+0x14u);\n'+fn[b:]
patched=fn[:a]+'    '+INSNS[0x535BA7][1]+'\n'+fn[b:]
if 'L_538971:' not in patched:patched=patched.replace('    /* 538971:', 'L_538971:\n    /* 538971:')
refs=sorted(set(re.findall(r'\bf_([0-9a-f]{8})\(\)',fn)))
known=sorted(int(x,16) for x in (root/'tools/recomp/functions.txt').read_text().split());cs=Cs(CS_ARCH_X86,CS_MODE_32)
pre='''#include "rt.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
Cpu cpu;Fpu fpu;uint8_t *g_mem;int rt_unwinding;
static unsigned calls,names,randoms;
#undef RT_AFTER_CALL
#define RT_AFTER_CALL() ((void)0)
void rt_bad_jump(uint32_t a,uint32_t b){fprintf(stderr,"jump %x %x\\n",a,b);abort();}
'''
for h in refs:
 addr=int(h,16);end=next((v for v in known if v>addr),addr+1024)
 ret=next((int(i.op_str,0) if i.op_str else 0 for i in cs.disasm(image.read(addr,end-addr),addr) if i.mnemonic=='ret'),0)
 body='calls++;'
 if addr in (0x539c60,0x53a1b0):body+='names++;cpu.eax=0x60000;'
 elif addr==0x90cfc0:body+='randoms++;cpu.eax=0;'
 elif addr==0x945640:body+='cpu.eax=(uint32_t)(int32_t)ST(0);fpop();'
 else:body+='cpu.eax=0;'
 pre+='void f_'+h+'(void){'+body+'cpu.esp+='+str(4+ret)+';}\n'
code=pre+original.replace('f_00535a80','original')+patched.replace('f_00535a80','patched')
code+='''
int main(void){
 enum{SIZE=0x1000000,STAFF=0x10000,STACK=0x800000};
 g_mem=calloc(1,SIZE);uint8_t *before=malloc(SIZE),*expected=malloc(SIZE);assert(g_mem&&before&&expected);
'''
# Static constants/jump tables/floating literals used by the original code.
for name,va,vsize,rptr,rsize,flags in image.sections:
 if name in ('.text','.rdata','.data'):
  data=image.read(va,min(vsize,rsize));p=out/(name[1:]+'.bin');p.write_bytes(data)
  code+=' {FILE *f=fopen("'+str(p.resolve())+'","rb");assert(f);assert(fread(g_mem+'+str(va)+',1,'+str(len(data))+',f)=='+str(len(data))+');fclose(f);}\n'
code+='''
 for(unsigned variant=0;variant<6;variant++){
  memset(g_mem+STAFF,0,110);wr32(g_mem,0xae23bc,STAFF);wr32(g_mem,0xae2364,1);
  wr32(g_mem,STAFF+4,0xfffffffeu);wr32(g_mem,STAFF+8,0xfffffffeu);
  wr16(g_mem,STAFF+0x12,2000);wr16(g_mem,0xae2c92,2026);wr16(g_mem,0xae2c90,181);
  g_mem[STAFF+0x5f]=6;g_mem[STAFF+0x6d]=0xbd;
  if(variant==1)g_mem[STAFF+0x6d]=0;
  if(variant==2)g_mem[STAFF+0x5f]=1;
  if(variant==3)wr32(g_mem,STAFF+0x39,0x20000);
  if(variant==4)wr32(g_mem,STAFF+0x61,0x30000);
  if(variant==5)wr32(g_mem,STAFF+0x69,0x40000);
  memset(g_mem+0x30000,0,70);memset(g_mem+0x40000,0,68);
  cpu=(Cpu){0};cpu.esp=STACK;wr32(g_mem,STACK,0x1234);wr32(g_mem,STACK+4,0xae2c90);
  fpu=(Fpu){0};Cpu input=cpu;Fpu fp=fpu;memcpy(before,g_mem,SIZE);calls=names=randoms=0;
  original();Cpu want=cpu;Fpu want_fp=fpu;unsigned old_names=names,old_randoms=randoms,old_calls=calls;memcpy(expected,g_mem,SIZE);
  cpu=input;fpu=fp;memcpy(g_mem,before,SIZE);calls=names=randoms=0;patched();
  assert(cpu.esp==want.esp);
  if(variant==0){printf("Dormant row: original %u name calls, %u RNG calls; patched %u/%u\\n",old_names,old_randoms,names,randoms);assert(old_names>0 && names==0 && randoms==0);assert(rd32(g_mem,STAFF+4)==0xfffffffeu);}
  else{assert(names==old_names && randoms==old_randoms && calls==old_calls);assert(!memcmp(&cpu,&want,sizeof cpu));assert(!memcmp(&fpu,&want_fp,sizeof fpu));assert(!memcmp(g_mem,expected,SIZE));}
 }
 puts("Full original initializer guard: reserved blanks avoid name/random generation; five non-placeholder variants preserve CPU, FPU, guest memory and service calls");
}
'''
c=out/'dormant_initialization.c';c.write_text(code);exe=out/'dormant_initialization'
subprocess.run(['cc','-O1','-I'+str(root/'src/recomp_rt'),str(c),'-lm','-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True,timeout=15)
