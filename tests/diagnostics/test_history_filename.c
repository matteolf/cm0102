/* Exercise the real fopen wrapper and append/read a real temporary store. */
#define _POSIX_C_SOURCE 200809L
#include "win.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;static uint64_t ticks;static int disk,force_fail,allow_control;
uint64_t host_unix_time_us(void){return ++ticks;}
void f_00945b00(void);
void o_005ce060(void){}void o_005ce2d0(void){}void o_004c7ac0(void){}
static unsigned calls;static char observed[1024];
void o_00945b00(void)
{
 calls++;snprintf(observed,sizeof observed,"%s",win_str(rt_arg(0)));
 /* Windows rejects control bytes; POSIX's native fopen would allow them. */
 for(const unsigned char *p=(const unsigned char *)observed;*p;p++)if(*p<32&&!allow_control){rt_ret_cdecl(0);return;}
 if(force_fail){rt_ret_cdecl(0);return;}
 if(disk){FILE *f=fopen(observed,win_str(rt_arg(1)));assert(f);assert(fwrite("record",1,6,f)==6);assert(!fclose(f));}
 rt_ret_cdecl(0x12345678u);
}
static void open_name(const char *name)
{
 strcpy(win_str(0x10000),name);strcpy(win_str(0x11000),"ab");cpu=(Cpu){.esp=0x20000,.ebx=91,.ecx=92,.df=1};
 wr32(g_mem,cpu.esp,0x40000000);wr32(g_mem,cpu.esp+4,0x10000);wr32(g_mem,cpu.esp+8,0x11000);
 f_00945b00();int bad=0;for(const unsigned char *p=(const unsigned char *)observed;*p;p++)if(*p<32)bad=1;
 assert(cpu.esp==0x20004&&cpu.eax==((bad&&!allow_control)||force_fail?0:0x12345678u)&&cpu.ebx==91&&cpu.ecx==92&&cpu.df==1);
 assert(!strcmp(observed,win_str(0x10000)));
}
int main(void)
{
 g_mem=calloc(1,0x30000);assert(g_mem);
 open_name("club cup history.tmp\001");assert(!strcmp(observed,"club cup history.tmp"));
 open_name("C:\\game\\club cup history.tmp\037");assert(!strcmp(observed,"C:\\game\\club cup history.tmp"));
 const char *unchanged[]={"club cup history.tmp","club cup history.tmp.bak","other.tmp\001","club cup history.tmpX","club cup history.tmp\001x","my club cup history.tmp\001","club cup history.tmp \001","club cup history.tmp\001\002","club cup history.tmp\xe9"};
 for(unsigned i=0;i<sizeof unchanged/sizeof *unchanged;i++){open_name(unchanged[i]);assert(!strcmp(observed,unchanged[i]));}
 allow_control=1;open_name("club cup history.tmp\001");assert(!strcmp(observed,"club cup history.tmp\001"));allow_control=0;
 force_fail=1;unsigned before=calls;open_name("club cup history.tmp\001");assert(calls==before+2&&!strcmp(observed,"club cup history.tmp"));force_fail=0;
 char dir[]="/tmp/gold-history-XXXXXX";assert(mkdtemp(dir));char name[1024],canonical[1024];snprintf(canonical,sizeof canonical,"%s/club cup history.tmp",dir);snprintf(name,sizeof name,"%s\001",canonical);disk=1;
 for(unsigned i=0;i<5;i++)open_name(name);FILE *f=fopen(canonical,"rb");assert(f);char data[31]={0};assert(fread(data,1,31,f)==30);fclose(f);assert(!strcmp(data,"recordrecordrecordrecordrecord"));
 assert(unlink(canonical)==0&&rmdir(dir)==0);assert(calls==26);free(g_mem);
 puts("History filename: targeted terminator recovery, unrelated names unchanged, original ABI and repeated disk appends passed");
}
