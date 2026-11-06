#include "win.h"
#include "youth_leagues.h"
#include "youth_leagues_runtime.h"
#include <stdlib.h>
/* Playing clubs precede two national-team records per nation. Same database
 * boundary as roster_slots.c. Club nation +0x53: season_divisions.c evidence. */
int youth_leagues_sync(void)
{
 unsigned year=rd16(g_mem,0xae2c92u),day=rd16(g_mem,0xae2c90u);
 if(year<2 || year>32765 || day>=youth_date(year+1,1,1)-youth_date(year,1,1))return 0;
 unsigned season=day>=youth_date(year,7,1)-youth_date(year,1,1)?year:year-1;
 if(youth_leagues_season()==season)return 1;
 uint32_t base=rd32(g_mem,0xae23b4u),n=rd32(g_mem,0xae235cu),nn=rd32(g_mem,0xae2350u),nations=rd32(g_mem,0xae23a8u);
 if(!base || !nations || (uint64_t)nn*2>=n || (uint64_t)base+(uint64_t)n*0x245>UINT32_MAX || (uint64_t)nations+(uint64_t)nn*0x122>UINT32_MAX)return 0;
 n-=2*nn;YouthEntrant *rows=malloc((size_t)n*sizeof *rows);if(!rows)return 0;
 uint32_t count=0;
 for(uint32_t i=0;i<n;i++){
  uint32_t c=base+i*0x245,np=rd32(g_mem,c+0x53);
  if(rd32(g_mem,c)!=i || np<nations || (np-nations)%0x122 || (np-nations)/0x122>=nn)continue;
  uint32_t nation=rd32(g_mem,np);if(nation>=nn)continue;
  rows[count++]=(YouthEntrant){i,nation};
 }
 int ok=count && youth_leagues_begin(season,rows,count);free(rows);return ok;
}
