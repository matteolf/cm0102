#include "rt.h"
#include "historical_capacity.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
uint8_t *g_mem;uint32_t rt_historical_spare,rt_historical_kept;
int main(void){
 g_mem=calloc(1,0x1000000);assert(g_mem);uint32_t base=0x10000,manager=0x2000,list=0x30000;
 wr32(g_mem,0xae23bc,base);wr32(g_mem,0xae2364,8);
 for(unsigned i=0;i<8;i++){uint32_t s=base+i*110;wr32(g_mem,s,i);g_mem[s+0x5f]=6;g_mem[s+0x6d]=0xbd;}
 g_mem[base+0x6d]=0;assert(rt_historical_slot_unused(base));g_mem[base+0x6d]=0xbd;
 assert(rt_historical_slot_unused(base));assert(!rt_historical_slot_unused(base+1));
 g_mem[base+110+0x6d]=0;wr32(g_mem,base+110+4,0x60000); /* named real person, no legacy inference */
 wr32(g_mem,base+220+0x61,0x50000);wr32(g_mem,base+330+0x69,0x51000);
 wr32(g_mem,base+440+0x39,0x52000);g_mem[base+550+0x5f]=2;
 for(unsigned i=1;i<6;i++)assert(!rt_historical_slot_unused(base+i*110));
 wr32(g_mem,manager+4,list);wr32(g_mem,manager+8,8);wr32(g_mem,manager+12,20);
 uint8_t keep[5*26];for(unsigned i=0;i<8;i++){memset(g_mem+list+i*26,0x30+i,26);wr32(g_mem,list+i*26,i);if(i>=1&&i<=5)memcpy(keep+(i-1)*26,g_mem+list+i*26,26);}
 assert(historical_retirements_prune(manager)==3);assert(rd32(g_mem,manager+8)==5 && rd32(g_mem,manager+12)==20 && rd32(g_mem,manager+4)==list);
 assert(!memcmp(keep,g_mem+list,sizeof keep));assert(!historical_retirements_prune(manager));
 wr32(g_mem,manager+8,21);assert(!historical_retirements_prune(manager));assert(rd32(g_mem,manager+8)==21);
 free(g_mem);puts("Retirement repair: reserved-only predicate, canonical identities, stable real records, preserved allocation and idempotence passed");
}
