"""Compare imported attribute encoding with actual original startup instructions.
Usage: python check_attribute_conversion.py <generated-dir> <output-dir>
Original normalization calls are stubs: this checks the missing absolute-to-CA
conversion stage, not the entire initialization or a particular user's database.
"""
from pathlib import Path
import re,subprocess,sys
root=Path(__file__).resolve().parents[2];gen,out=map(Path,sys.argv[1:]);out.mkdir(parents=True,exist_ok=True)
s=(gen/'fn_014.c').read_text()
def fn(address):
 a=s.index('void f_'+address+'(void)');b=s.find('\nvoid ',a+5)
 return s[a:b if b>=0 else len(s)]
chunk=s[s.index('L_5389b8:'):s.index('L_538a70:')]
head='''#include "rt.h"
#include "win/historical_attributes.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
#undef RT_AFTER_CALL
#define RT_AFTER_CALL() ((void)0)
void f_00538ec0(void){cpu.esp+=4;}
void f_00538bc0(void){cpu.esp+=4;}
'''
head+=fn('0053a610')+fn('0053aa10')
head+='''static void original(void){
 uint8_t *const M=g_mem;
 uint32_t eax=0,ecx=0,edx=0,ebx=0,esp=cpu.esp,ebp=0x10000,esi=0xffffff81u,edi=0x20000;
 uint32_t ad=0,t0=0,t1=0,t2=0,t3=0;uint64_t q0=0;double d0=0;
 const uint32_t esp0=esp;Flags F={K_RAW|SZ4,0,0,2,0};
'''+chunk+'''}
int main(void){
 g_mem=calloc(1,0x100000);assert(g_mem);uint8_t raw[70],resolved[70],expected[70];unsigned cases=0;
 for(unsigned ca=1;ca<=200;ca++)for(unsigned value=1;value<=20;value++){
  memset(raw,0,sizeof raw);wr16(raw,5,ca);wr16(raw,7,200);
  for(unsigned off=0xf;off<=0x44;off++)raw[off]=(uint8_t)(1+(value+off)%20);
  memcpy(g_mem+0x20000,raw,70);wr32(g_mem,0x10000+0x61,0x20000);
  cpu=(Cpu){0};cpu.esp=0x80000;original();memcpy(expected,g_mem+0x20000,70);
  historical_attributes_prepare(g_mem+0x20000,raw,raw,(int)ca,(int)ca,20);
  assert(!memcmp(expected,g_mem+0x20000,70));cases++;
 }
 memset(raw,0,sizeof raw);memset(resolved,17,sizeof resolved);
 historical_attributes_prepare(expected,raw,resolved,100,100,17);
 assert(expected[0xf]==0 && expected[0x1a]==0); /* unused positions stay absent */
 assert(expected[0x17]==17 && expected[0x18]==17 && expected[0x19]==17);
 raw[0x13]=20;raw[0x18]=20; /* known left midfielder: never add other sides */
 historical_attributes_prepare(expected,raw,resolved,100,100,17);
 assert(expected[0x13]==20 && expected[0x17]==0 && expected[0x18]==20 && expected[0x19]==0);
 assert(expected[0x1b]==17 && expected[0x1c]==17 && expected[0x1d]==17);
 assert(expected[0x21]==17 && (int8_t)expected[0x23]==35);
 for(unsigned i=0;i<70;i++)assert(raw[i]==((i==0x13 || i==0x18)?20:0));
 free(g_mem);printf("%u original startup conversion cases passed; missing skills resolved without changing absent positions\\n",cases);
}
'''
c=out/'attribute_conversion.c';c.write_text(head);exe=out/'attribute_conversion'
subprocess.run(['cc','-O1','-I'+str(root/'src/recomp_rt'),str(c),str(root/'src/recomp_rt/win/historical_attributes.c'),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
