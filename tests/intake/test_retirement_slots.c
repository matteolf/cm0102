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
 wr32(g_mem,manager+8,5);
 assert(historical_retirement_index_find(manager,1)==-1);
 historical_retirement_index_begin(manager);
 for(unsigned i=1;i<=5;i++)assert(historical_retirement_index_find(manager,i)==(int)i-1);
 assert(historical_retirement_index_find(manager,0)==5);
 /* Relocation preserves row indexes, and new records are indexed once. */
 memcpy(g_mem+0x40000,g_mem+list,5*26);wr32(g_mem,manager+4,0x40000);
 wr32(g_mem,0x40000+5*26,1);wr32(g_mem,0x40000+6*26,0);wr32(g_mem,manager+8,7);
 assert(historical_retirement_index_find(manager,1)==0);
 assert(historical_retirement_index_find(manager,0)==6);
 assert(historical_retirement_index_find(manager,7)==7);
 assert(historical_retirement_index_find(manager,99)==-1);
 assert(historical_retirement_index_find(manager+16,1)==-1);
 wr32(g_mem,manager+8,1);assert(historical_retirement_index_find(manager,1)==-1);
 historical_retirement_index_end();historical_retirement_index_begin(manager);
 assert(historical_retirement_index_find(manager,1)==0);
 wr32(g_mem,manager+8,21);assert(historical_retirement_index_find(manager,1)==-1);
 historical_retirement_index_end();
 free(g_mem);puts("Retirement repair and index: stable records, relocation, appends, first duplicate, invalid data and scan lifetime passed");
}
