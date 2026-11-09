"""Run native path assembly, strlen, strcpy, strdup and FILE_LLIST ctor/dtor
with a bounded allocator. Test the filename snapshot against controlled damage.
Usage: python test_history_filename.py <generated-dir> <work-dir>
"""
from pathlib import Path
import re,sys,subprocess
root=Path(__file__).resolve().parents[2];gen,out=Path(sys.argv[1]),Path(sys.argv[2]);out.mkdir(parents=True,exist_ok=True)
def function(h):
 for p in gen.glob('fn_*.c'):
  s=p.read_text();m=re.search(r'void [fo]_'+h+r'\(void\)\n\{',s)
  if m:return s[m.start():s.find('\nvoid ',m.end())]
 raise AssertionError(h)
addresses=['0090bde0','0090cf20','00952f5b','009488e0','0094c3a0','0058e280','0058e330']
bodies=[]
for h in addresses:
 b=function(h);name=('o_' if h.startswith('0058') else 'f_')+h
 b=re.sub(r'void [fo]_'+h,r'void '+name,b,1);bodies.append(b)
refs=sorted(set(re.findall(r'\bf_([0-9a-f]{8})\(\)',''.join(bodies))))
code='''#include "win.h"
#include "file_list_paths.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
Cpu cpu;Fpu fpu;uint8_t *g_mem;int rt_unwinding;
const uint32_t rt_site_club_history_file_list=0x442cabu;
static uint32_t destination,allocated,frees;
#undef RT_AFTER_CALL
#define RT_AFTER_CALL() ((void)0)
void rt_bad_jump(uint32_t a,uint32_t b){fprintf(stderr,"jump %x %x\\n",a,b);abort();}
'''
code+='\n'.join('void f_'+h+'(void);' for h in refs)+'\n'
for h in refs:
 if h in addresses:continue
 if h=='00944e46':body='allocated=rt_arg(0);assert(allocated<512);memset(g_mem+destination,1,512);rt_ret_cdecl(destination);'
 elif h=='0090bc50':body='rt_ret_cdecl(0x11000);'
 elif h=='009452ca':body='assert(rt_arg(0)==destination);frees++;rt_ret_cdecl(0);'
 else:body='fprintf(stderr,"unexpected service '+h+'\\n");abort();'
 code+='void f_'+h+'(void){'+body+'}\n'
code+=''.join(bodies)
code+='''
void f_0058e280(void);void f_0058e330(void);
static void frame(uint32_t self){cpu=(Cpu){.esp=0xa00000,.ecx=self,.ebx=17,.esi=23,.edi=29};wr32(g_mem,cpu.esp,RT_RETURN_ADDR);}
int main(void){
 g_mem=calloc(1,0x1000000);assert(g_mem);const char *name="club cup history.tmp";
 const char *folders[]={"","C:/Games","C:/Long Folder"};unsigned cases=0;
 strcpy(win_str(0x9c3730),"\\\\");
 for(unsigned f=0;f<3;f++)for(unsigned s=0;s<4;s++)for(unsigned d=0;d<4;d++){
  strcpy(win_str(0x11000),folders[f]);strcpy(win_str(0x10000+s),name);destination=0x30000+d;
  frame(0);wr32(g_mem,cpu.esp+4,0x12000);wr32(g_mem,cpu.esp+8,0x10000+s);f_0090bde0();uint32_t source=cpu.eax;
  char expected[256];if(f)snprintf(expected,sizeof expected,"%s\\\\%s",folders[f],name);else snprintf(expected,sizeof expected,"%s",name);
  assert(!strcmp(win_str(source),expected));
  frame(0x40000);wr32(g_mem,cpu.esp+4,source);wr32(g_mem,cpu.esp+8,11);f_0058e280();
  assert(cpu.eax==0x40000 && cpu.esp==0xa0000c && cpu.ebx==17 && cpu.esi==23 && cpu.edi==29);
  assert(allocated==strlen(expected)+1 && rd32(g_mem,0x40000)==destination && rd32(g_mem,0x40004)==11 && !strcmp(win_str(destination),expected));
  size_t n=strlen(expected);
  if(!f&&!s&&!d){
   g_mem[destination+n]=1;file_list_paths_check("injected test damage");assert(g_mem[destination+n]==1);
   file_list_paths_prepare_open(destination,0x58e379);assert(!strcmp(win_str(destination),expected));
   g_mem[destination]='X';g_mem[destination+n]=1;file_list_paths_prepare_open(destination,0x58e379);assert(g_mem[destination]=='X' && g_mem[destination+n]==1);g_mem[destination]='c';
   wr32(g_mem,0x40004,12);file_list_paths_prepare_open(destination,0x58e379);assert(g_mem[destination+n]==1);wr32(g_mem,0x40004,11);
   g_mem[destination+n]=2;file_list_paths_prepare_open(destination,0x58e379);assert(g_mem[destination+n]==2);
   g_mem[destination+n]=1;file_list_paths_prepare_open(destination,0x58e379);assert(!strcmp(win_str(destination),expected));
  }
  frame(0x40000);f_0058e330();assert(cpu.esp==0xa00004);g_mem[destination+n]=1;file_list_paths_prepare_open(destination,0x58e379);assert(g_mem[destination+n]==1);cases++;
 }
 assert(frees==cases);
 strcpy(win_str(0x2000),name);g_mem[0x2000+20]=1;g_mem[0x2000+21]=0;destination=0x35000;
 frame(0x41000);wr32(g_mem,cpu.esp,rt_site_club_history_file_list);wr32(g_mem,cpu.esp+4,0x2000);wr32(g_mem,cpu.esp+8,11);f_0058e280();
 assert(!strcmp(win_str(destination),name) && !strcmp(win_str(0x2000),name) && allocated==21);
 frame(0x41000);f_0058e330();assert(frees==cases+1);
 g_mem[0x2000+20]=1;g_mem[0x2000+21]=0;destination=0x36000;
 frame(0x42000);wr32(g_mem,cpu.esp+4,0x2000);wr32(g_mem,cpu.esp+8,11);f_0058e280();
 assert(g_mem[destination+20]==1 && g_mem[0x2000+20]==1 && allocated==22);
 file_list_paths_prepare_open(destination,0x58e379);assert(g_mem[destination+20]==1);
 frame(0x42000);f_0058e330();assert(frees==cases+2);
 free(g_mem);printf("%u original path/CRT/FILE_LLIST construction cases passed; recorded terminator-only repair, changed-prefix/owner/other-byte guards and destruction passed\\n",cases);
}
'''
src=out/'history_filename.c';src.write_text(code);binary=out/'history_filename'
subprocess.run(['cc','-O1','-fwrapv','-fno-strict-aliasing','-I',str(root/'src/recomp_rt'),'-I',str(root/'src/recomp_rt/win'),str(src),str(root/'src/recomp_rt/win/file_list_paths.c'),'-lm','-o',str(binary)],check=True)
subprocess.run([str(binary)],check=True)
