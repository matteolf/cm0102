#include "../../src/recomp_rt/win/injury_init.c"
#include <assert.h>
#include <stdlib.h>
uint8_t *g_mem;static int changes=1;
int season_game_changes(void){return changes;}
int rt_historical_slot_unused(uint32_t s){return g_mem[s+0x6d]==0xbd;}
int main(void){
 g_mem=calloc(1,0x1000000);assert(g_mem);wr32(g_mem,0xae23bc,0x10000);wr32(g_mem,0xae2364,12000);wr16(g_mem,0xae2c92,1900);
 for(unsigned i=0;i<12000;i++){uint32_t s=0x10000+i*110;if(i<9000)g_mem[s+0x6d]=0xbd;else if(i<10000){wr32(g_mem,s+0x61,1);wr16(g_mem,s+0x12,1901);}else if(i<11000){wr32(g_mem,s+0x61,1);wr16(g_mem,s+0x12,1870);}}
 assert(rt_injury_staff_population()==2000);assert(rd32(g_mem,0xae2364)==12000);
 changes=0;assert(rt_injury_staff_population()==12000);changes=1;
 for(unsigned i=9000;i<10000;i++)wr16(g_mem,0x10000+i*110+0x12,1880);
 assert(rt_injury_staff_population()==3000);assert(rd32(g_mem,0xae23bc)==0x10000);free(g_mem);puts("PASS injury population excludes reserved/future rows and preserves native sampling size");
}
