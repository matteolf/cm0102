"""Execute the original complete periodic retirement scanner and unemployment
predicate. Only external services/storage are doubled. Proves reserved rows are
accepted as unemployed and quadratic list lookups disappear with the guard.
Usage: python test_dormant_retirements.py <generated-dir> <original-exe> <out>
"""
from pathlib import Path
import re,sys,subprocess
root=Path(__file__).resolve().parents[2];sys.path.insert(0,str(root/'tools/recomp'))
from pe import Image
from widescreen import INSNS
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
gen,exe,out=Path(sys.argv[1]),Image(sys.argv[2]),Path(sys.argv[3]);out.mkdir(parents=True,exist_ok=True)
def function(address):
 for p in gen.glob('fn_*.c'):
  s=p.read_text();m=re.search(r'void [fo]_'+address+r'\(void\)\n\{',s)
  if m:return s[m.start():s.find('\nvoid ',m.end())]
 raise AssertionError(address)
scan=function('007a5790');a=scan.index('    /* 7a5806:');b=scan.index('    /* 7a580a:',a)
base=scan[:a]+'''    ad=edi+0x18u;t0=R8(ad);t1=0x1eu;t2=(t0-t1)&0xffu;SETF(K_SUB|SZ1,t0,t1,t2,0);
'''+scan[b:]
patched=scan[:a]+'    '+INSNS[0x7A5806][1]+'\n'+scan[b:]
assert 'L_7a58ba:' in patched
unemployed=function('007a8050')
# Verify both patched instructions against the executable independently of the generator.
cs=Cs(CS_ARCH_X86,CS_MODE_32)
for pc in (0x7A5806,0x7A594B,0x7A5852):
 i=next(cs.disasm(exe.read(pc,16),pc));assert f'{i.mnemonic} {i.op_str}'==INSNS[pc][0]
refs=sorted(set(re.findall(r'\bf_([0-9a-f]{8})\(\)',base+unemployed)))
known=sorted(int(x,16) for x in (root/'tools/recomp/functions.txt').read_text().split())
pre='''#include "rt.h"
#include "historical_capacity.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
Cpu cpu;Fpu fpu;uint8_t *g_mem;int rt_unwinding;
uint32_t rt_historical_spare,rt_historical_kept;
static unsigned randoms,added;static uint64_t comparisons;
#undef RT_AFTER_CALL
#define RT_AFTER_CALL() ((void)0)
void rt_bad_jump(uint32_t a,uint32_t b){fprintf(stderr,"jump %x %x\\n",a,b);abort();}
'''
pre+='\n'.join('void f_'+h+'(void);' for h in refs)+'\n'
for h in refs:
 if h=='007a8050':continue
 addr=int(h,16);end=next(v for v in known if v>addr)
 ret=next((int(i.op_str,0) if i.op_str else 0 for i in cs.disasm(exe.read(addr,end-addr),addr) if i.mnemonic=='ret'),0)
 body='cpu.eax=0;'
 if h=='007a8510':body='uint32_t m=cpu.ecx,n=rd32(g_mem,m+8),d=rd32(g_mem,m+4),p=rt_arg(0);assert(n<rd32(g_mem,m+12));memcpy(g_mem+d+n*26,g_mem+p,26);wr32(g_mem,m+8,n+1);added++;cpu.eax=1;'
 elif h=='0090cfc0':body='randoms++;cpu.eax=0;'
 pre+='void f_'+h+'(void){'+body+'cpu.esp+='+str(4+ret)+';}\n'
base=base.replace('    /* 7a5862:', '    comparisons++;\n    /* 7a5862:')
patched=patched.replace('    /* 7a5862:', '    comparisons++;\n    /* 7a5862:')
code=pre+function('005d6250')+unemployed+re.sub(r'void [fo]_007a5790', 'void original',base)+re.sub(r'void [fo]_007a5790','void patched',patched)
code+='''
static void indexed(void){historical_retirement_index_begin(cpu.ecx);patched();historical_retirement_index_end();}
enum {SIZE=0x1000000,STAFF=0x10000,MGR=0x9000,QUEUE=0x400000,META=0x500000,STACK=0xa00000};
static void init(unsigned n,int variant){
 memset(g_mem,0,SIZE);cpu=(Cpu){.esp=STACK,.ecx=MGR,.ebx=31,.edi=37};fpu=(Fpu){0};
 wr32(g_mem,0xae23bc,STAFF);wr32(g_mem,0xae2364,n);wr32(g_mem,0xae2d0c,META);
 wr32(g_mem,MGR+4,QUEUE);wr32(g_mem,MGR+12,n+1);wr16(g_mem,0xae2c90,250);wr16(g_mem,0xae2c92,2001);
 wr32(g_mem,0xde1f54,0x800000);
 for(unsigned i=0;i<n;i++){uint32_t s=STAFF+i*110;wr32(g_mem,s,i);g_mem[s+0x5f]=6;g_mem[s+0x6d]=i<n-16?0xbd:0;if(i>=n-16)wr32(g_mem,s+4,0x700000);
  if(variant==1){g_mem[s+0x6d]=0;wr32(g_mem,s+4,0x700000);}
  if(variant==2)g_mem[s+0x5f]=2;
  if(variant==3)wr32(g_mem,s+0x61,0x700000);
  if(variant==4)wr32(g_mem,s+0x69,0x700000);
  if(variant==5)wr32(g_mem,s+0x39,0x700000);
 }
 added=randoms=0;comparisons=0;
}
int main(void){
 g_mem=malloc(SIZE);uint8_t *expected=malloc(SIZE);assert(g_mem&&expected);
 init(32,0);for(unsigned d=249;d<=251;d++){cpu.esp=STACK;wr32(g_mem,STACK+4,d);f_005d6250();assert((cpu.eax&0xffu)==(d==250));}
 unsigned n=12000;init(n,0);clock_t a=clock();original();double old=(double)(clock()-a)/CLOCKS_PER_SEC;
 unsigned bad=added;uint64_t old_cmp=comparisons;assert(bad==n-16 && !randoms);
 init(n,0);a=clock();patched();double fixed=(double)(clock()-a)/CLOCKS_PER_SEC;
 assert(!added && !comparisons && !randoms);
 printf("Original native scanner: %u dummy retirements, %llu list comparisons (%.3fs); patched: zero dummy retirements/comparisons (%.3fs)\\n",bad,(unsigned long long)old_cmp,old,fixed);
 for(int v=1;v<=5;v++){
  init(128,v);original();Cpu wanted=cpu;Fpu fp=fpu;unsigned add=added,rng=randoms;memcpy(expected,g_mem,SIZE);
  init(128,v);patched();assert(!memcmp(&cpu,&wanted,sizeof cpu));assert(!memcmp(&fpu,&fp,sizeof fpu));assert(added==add && randoms==rng);assert(!memcmp(g_mem,expected,SIZE));
 }
 /* Real named people still trigger quadratic searches after the dormant-row
  * guard. Cover existing duplicate IDs (first match), absent IDs, appends and
  * repeated scans without retaining any cache between calls. */
 for(unsigned trial=0;trial<3;trial++){
  unsigned count=trial==2?20000:256,queued=count/2;
  init(count,1);wr32(g_mem,MGR+8,queued);wr32(g_mem,MGR+12,count*2+1);
  for(unsigned i=0;i<queued;i++)wr32(g_mem,QUEUE+i*26,(i/2)*2);
  a=clock();patched();double slow=(double)(clock()-a)/CLOCKS_PER_SEC;
  Cpu wanted=cpu;Fpu fp=fpu;unsigned add=added,rng=randoms;uint64_t searches=comparisons;memcpy(expected,g_mem,SIZE);
  init(count,1);wr32(g_mem,MGR+8,queued);wr32(g_mem,MGR+12,count*2+1);
  for(unsigned i=0;i<queued;i++)wr32(g_mem,QUEUE+i*26,(i/2)*2);
  a=clock();indexed();double fast=(double)(clock()-a)/CLOCKS_PER_SEC;
  assert(!memcmp(&cpu,&wanted,sizeof cpu));assert(!memcmp(&fpu,&fp,sizeof fpu));
  assert(added==add && randoms==rng && !comparisons);assert(!memcmp(g_mem,expected,SIZE));
  printf("Named staff %u: %llu linear comparisons (%.3fs), indexed zero (%.3fs); identical memory/CPU/FPU/RNG\\n",count,(unsigned long long)searches,slow,fast);
 }
 free(expected);free(g_mem);puts("Five non-placeholder variants retain all guest memory, CPU/FPU and RNG calls");
}
'''
src=out/'retirements.c';src.write_text(code);binary=out/'retirements'
subprocess.run(['cc','-O1','-fwrapv','-fno-strict-aliasing','-I',str(root/'src/recomp_rt'),'-I',str(root/'src/recomp_rt/win'),str(src),str(root/'src/recomp_rt/win/historical_capacity.c'),'-lm','-o',str(binary)],check=True)
subprocess.run([str(binary)],check=True)
