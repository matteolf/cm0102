#include "win.h"
#include "rt_host.h"
#include "database_integrity.h"

#include <assert.h>
#include <stdlib.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static unsigned human_calls,freed;
uint32_t rt_block_size(uint32_t p){return p==0x600000u?32*79u:p==0x700000u?4*80u:0;}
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
 for(unsigned i=0;i<3;i++){cpu.esp=0x10000;wr32(g_mem,cpu.esp+4,i==0?0x100000-581:i==1?0x100001:0x100000+581);f_00600a50();assert(human_calls==2&&!cpu.eax);}
 cpu.esp=0x10000;cpu.ecx=0x500000;wr32(g_mem,cpu.ecx+0x20,0x20000);wr32(g_mem,cpu.ecx+0x24,0x78389890);wr32(g_mem,cpu.ecx+0x28,0x30000);f_00544f30();assert(freed==2&&!rd32(g_mem,0x500000+0x24));
 /* Load repair changes only invalid indexes, never contract/player bytes. */
 wr32(g_mem,0xae2d0c,0x600000);wr32(g_mem,0xae2d10,32);wr32(g_mem,0xae1050,0x500000);
 wr32(g_mem,0x500000,0x700000);wr32(g_mem,0x500004,4);wr32(g_mem,0x500008,4);wr32(g_mem,0xae235c,2);
 for(unsigned i=0;i<32;i++){memset(g_mem+0x600000+i*79,0xaa,79);wr32(g_mem,0x600000+i*79,UINT32_MAX);wr32(g_mem,0x600004+i*79,UINT32_MAX);}
 for(unsigned i=0;i<4;i++){uint32_t c=0x700000+i*80;wr32(g_mem,c,i<2?i+1:3);wr32(g_mem,c+4,i==3?1:0);g_mem[c+0x35]=i==1?199:2;}
 wr32(g_mem,0x600000+79,9999);wr32(g_mem,0x600004+2*79,9999);wr32(g_mem,0x600000+3*79,9999);wr32(g_mem,0x600000+4*79,0);
 wr32(g_mem,0x200000+3*110+0x39,0x100000+581);
 uint8_t contracts[320],players[3520];memcpy(contracts,g_mem+0x700000,sizeof contracts);memcpy(players,g_mem+0x200000,sizeof players);
 database_integrity_loaded();assert(rd32(g_mem,0x600000+79)==0&&rd32(g_mem,0x600004+2*79)==1&&rd32(g_mem,0x600000+3*79)==3&&rd32(g_mem,0x600000+4*79)==UINT32_MAX);
 assert(!memcmp(contracts,g_mem+0x700000,sizeof contracts)&&!memcmp(players,g_mem+0x200000,sizeof players));
 for(unsigned i=0;i<32;i++)for(unsigned k=8;k<79;k++)assert(g_mem[0x600000+i*79+k]==0xaa);
 uint8_t indexes[32*79];memcpy(indexes,g_mem+0x600000,sizeof indexes);database_integrity_loaded();assert(!memcmp(indexes,g_mem+0x600000,sizeof indexes));
 free(g_mem);puts("PASS nation-less unmanaged clubs avoid NULL national lookup; stale language owner detached without leaking valid buffers");return 0;
}
