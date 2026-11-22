#include "../../src/recomp_rt/win/season_super_cups.c"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static int year=1900;static uint32_t winner,cup_winner,cup_second,heap=0x500000;
int season_code_on(void){return 1;}
int season_start_year(void){return year;}
int season_changing_rules(void){return 1;}
uint32_t rt_callback(uint32_t fn,int nargs,const uint32_t *a)
{
 if(fn==F_MALLOC){assert(nargs==1);uint32_t p=heap;heap+=a[0];return p;}
 assert(fn==F_PLACED&&nargs==2);
 return a[0]==0x300000+10*RECORD_SIZE?(a[1]?0:winner):(a[1]?cup_second:cup_winner);
}
static void frame(void){cpu.esp=0x1000;cpu.ecx=0x200000;wr32(g_mem,cpu.esp,0x12345678);}
int main(void)
{
 g_mem=calloc(1,0xc00000);assert(g_mem);
 wr32(g_mem,COMP_RECORDS,0x300000);wr32(g_mem,cups[0].league,10);wr32(g_mem,cups[0].cup,11);
 wr32(g_mem,CLUBS,0x400000);wr32(g_mem,CLUB_COUNT,4);wr32(g_mem,CLUB_COUNT_LESS,0);
 for(unsigned i=0;i<4;i++){
  uint32_t c=0x400000+i*CLUB_SIZE;wr32(g_mem,c,i);
  wr32(g_mem,c+0x57,0x300000+(i==3?12:10)*RECORD_SIZE);
  wr32(g_mem,c+CLUB_LAST_DIVISION,rd32(g_mem,c+0x57));g_mem[c+CLUB_LAST_PLACE]=i+1;
 }
 wr32(g_mem,0x300000+10*RECORD_SIZE,10);wr32(g_mem,0x300000+12*RECORD_SIZE,12);
 frame();assert(historical_super_teams(cpu.ecx,&cups[0]));
 uint32_t list=rd32(g_mem,0x200000+CUP_TEAM_LIST);assert(rd16(g_mem,0x200000+CUP_TEAMS)==2);
 assert(rd32(g_mem,list)==0x400000&&rd32(g_mem,list+6)==0x400000+CLUB_SIZE&&cpu.eax==1&&cpu.esp==0x1004);
 winner=0x400000;cup_winner=0x400000;cup_second=0;
 frame();assert(historical_super_teams(cpu.ecx,&cups[0]));list=rd32(g_mem,0x200000+CUP_TEAM_LIST);
 assert(rd32(g_mem,list)==winner&&rd32(g_mem,list+6)!=winner);
 cup_winner=0x400000+2*CLUB_SIZE;frame();assert(!historical_super_teams(cpu.ecx,&cups[0]));
 year=2001;cup_winner=0;frame();assert(!historical_super_teams(cpu.ecx,&cups[0]));
 free(g_mem);puts("Historical super cup: missing histories, distinct league qualifiers, available winners and native 2001 path passed");return 0;
}
