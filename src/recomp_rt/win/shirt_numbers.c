#include "win.h"
#include "shirt_numbers.h"
#include "player_visibility.h"
#include <stdlib.h>

static int readable(uint32_t p){return p>=0x10000u && p<0xfff00000u;}
static uint32_t call(uint32_t fn,uint32_t self,int n,const uint32_t *args)
{
 if(rt_unwinding)return 0;
 Cpu saved=cpu;cpu.ecx=self;uint32_t result=rt_callback(fn,n,args);
 if(!rt_unwinding)cpu=saved;
 return result;
}
int shirt_number_get(uint32_t club,uint32_t person)
{
 if(!readable(club)||!readable(person))return 0;
 uint32_t args[]={person,club};
 return (int8_t)call(0x85a760u,rd32(g_mem,0xdd7ef0u),2,args);
}
static void set(uint32_t club,uint32_t person,int number)
{
 uint32_t args[]={person,club,(uint32_t)number};
 call(0x85a850u,rd32(g_mem,0xdd7ef0u),3,args);
}
int shirt_number_change(uint32_t club,uint32_t person,unsigned number)
{
 if(rt_unwinding || number>50 || !readable(club) || !readable(person) ||
    rd32(g_mem,person)>=rd32(g_mem,0xae2364u) || !readable(rd32(g_mem,person+0x61)) || !player_is_visible(person))return 0;
 uint32_t owner[]={club,0,1};
 if(!call(0x600c90u,0,3,owner)||rt_unwinding)return 0;
 uint32_t data=rt_club_roster_data(club,0),capacity=rt_club_roster_capacity(club),holder=0;
 int found=0,old=shirt_number_get(club,person),other_old=0;
 if(rt_unwinding || abs(old)>50)return 0;
 for(uint32_t i=0;i<capacity;i++){
  uint32_t p=rd32(g_mem,data+i*4);
  if(p==person){found=1;continue;}
  if(!readable(p)||!rd32(g_mem,p+0x61))continue;
  int n=shirt_number_get(club,p);if(rt_unwinding)return 0;
  if(number && abs(n)==(int)number){if(holder && holder!=p)return 0;holder=p;other_old=n;}
  /* Do not move an existing duplicate onto the number's previous owner. */
  if(number && old && abs(n)==abs(old) && abs(old)!=(int)number)return 0;
 }
 if(!found)return 0;
 if(abs(old)==(int)number)return 1;
 /* The original screen swaps the two contract values at 0x47b870/0x47b88a.
  * For an unnumbered player, the old holder becomes unnumbered explicitly. */
 if(holder)set(club,holder,abs(old));
 if(rt_unwinding)return 0;
 set(club,person,(int)number);if(rt_unwinding)return 0;
 int actual=shirt_number_get(club,person),other=holder?shirt_number_get(club,holder):abs(old);
 if(rt_unwinding)return 0;
 if(actual==(int)number && other==abs(old))return 1;
 /* A stale/missing contract can make the original setter do nothing. */
 set(club,person,old);if(holder && !rt_unwinding)set(club,holder,other_old);
 return 0;
}
