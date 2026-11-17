#include "win.h"
#include "rt_host.h"

#include <assert.h>
#include <stdlib.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static unsigned human_calls,freed;
int rt_is_block(uint32_t p){return p==0x20000u||p==0x30000u;}
void o_00600a50(void){human_calls++;rt_ret_cdecl(17);}
void o_00544f30(void){for(unsigned i=0x20;i<0x40;i+=4){uint32_t p=rd32(g_mem,cpu.ecx+i);if(p){assert(rt_is_block(p));freed++;}}rt_ret_stdcall(0,0);}
void f_00600a50(void);void f_00544f30(void);
int main(void){
 g_mem=calloc(1,0x1000000);assert(g_mem);cpu.esp=0x10000;
 wr32(g_mem,0xae23b4,0x100000);wr32(g_mem,0xae235c,1);wr32(g_mem,0xae23bc,0x200000);wr32(g_mem,0xae2364,32);
 wr32(g_mem,cpu.esp+4,0x100000);f_00600a50();assert(!human_calls&&!cpu.eax);
 cpu.esp=0x10000;wr32(g_mem,0x100000+0xcf,0x200000);f_00600a50();assert(!human_calls&&!cpu.eax);
 cpu.esp=0x10000;wr32(g_mem,0x100000+0xcf,0x200000+16*110);f_00600a50();assert(human_calls==1&&cpu.eax==17);
 cpu.esp=0x10000;wr32(g_mem,0x100000+83,0x400000);f_00600a50();assert(human_calls==2);
 cpu.esp=0x10000;cpu.ecx=0x500000;wr32(g_mem,cpu.ecx+0x20,0x20000);wr32(g_mem,cpu.ecx+0x24,0x78389890);wr32(g_mem,cpu.ecx+0x28,0x30000);f_00544f30();assert(freed==2&&!rd32(g_mem,0x500000+0x24));
 free(g_mem);puts("PASS nation-less unmanaged clubs avoid NULL national lookup; stale language owner detached without leaking valid buffers");return 0;
}
