/* A historical start must fill the native holder slot without inventing an
 * honour, reusing a placed club, or affecting normal winner lookups. */
#include "../../src/recomp_rt/win/season_uefa_seeding.c"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;
static uint32_t native_winner;
void o_004afd80(void){cpu.eax=native_winner;cpu.esp+=4;}
static void lookup(void){f_004afd80();}
static void query(uint32_t self,uint32_t rec,int place)
{
 cpu.esp=0x10000;wr32(g_mem,cpu.esp+4,rec);wr32(g_mem,cpu.esp+8,place);
 native_early_assignment(self,lookup);
 assert(cpu.esp==0x10004&&!early_native_seeding);
}
int main(void)
{
 g_mem=calloc(1,0xb00000);assert(g_mem);
 uint32_t self=0x20000,records=0x30000,clubs=0x40000,nation=0x50000;
 wr16(g_mem,self+0x439,1900);g_mem[self+0x438]=1;wr32(g_mem,self+4,nation);
 wr32(g_mem,COMP_RECORDS,records);wr32(g_mem,KEY_CL,0);wr32(g_mem,KEY_UC,1);
 wr32(g_mem,CLUBS,clubs);wr32(g_mem,CLUB_COUNT,3);
 for(unsigned i=0;i<3;i++){
  uint32_t c=clubs+i*CLUB_SIZE;wr32(g_mem,c+0x53,nation);
  wr32(g_mem,c+0x1db,UINT32_MAX);wr16(g_mem,c+0x80,9000-i*1000);
 }
 wr32(g_mem,clubs+0x1db,42); /* strongest already placed */
 query(self,records,0);assert(cpu.eax==clubs+CLUB_SIZE);
 wr32(g_mem,clubs+CLUB_SIZE+0x53,nation+290); /* not a participating association */
 query(self,records,0);assert(cpu.eax==clubs+2*CLUB_SIZE);
 native_winner=clubs;query(self,records,0);assert(cpu.eax==clubs);
 native_winner=0;query(self,records,1);assert(!cpu.eax);
 query(self,records+2*0x6b,0);assert(!cpu.eax);
 wr16(g_mem,self+0x439,2001);query(self,records,0);assert(!cpu.eax);
 assert(!rd32(g_mem,0xae23d4)&&!rd32(g_mem,0xae237c)); /* history untouched */
 free(g_mem);puts("PASS early native holder seeding, eligibility and normal history lookups");return 0;
}
