#include "../../src/recomp_rt/win/setup_league_groups.c"
#include <assert.h>
#include <stdlib.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
unsigned season_domestic_setup_region(unsigned index){return index>=35?SEASON_UPDATE_ASIA:0;}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);uint32_t base=0x10000,nation=0x20000;
 wr32(g_mem,CONTINENT_TABLE,base);wr32(g_mem,CONTINENT_COUNT,6);
 for(unsigned i=0;i<6;i++){wr32(g_mem,base+i*CONTINENT_SIZE,i);wr32(g_mem,0x9cfa08+i*4,i);}
 wr32(g_mem,nation+NATION_CONTINENT,base+SEASON_CONF_ASIA*CONTINENT_SIZE);
 memcpy(g_mem+nation+83,"KOR ",4);assert(league_continent(29,nation)==base+SEASON_CONF_ASIA*CONTINENT_SIZE);
 memcpy(g_mem+nation+83,"CDS",4);assert(league_continent(29,nation)==base+SEASON_CONF_ASIA*CONTINENT_SIZE);
 memcpy(g_mem+nation+83,"AUS",4);assert(league_continent(35,nation)==base+SEASON_CONF_OCEANIA*CONTINENT_SIZE);
 free(g_mem);puts("League geography: padded Korea code, translated code and Australia passed");
}
