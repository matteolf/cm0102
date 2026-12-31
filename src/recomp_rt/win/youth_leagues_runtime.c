#include "win.h"
#include "playable_divisions.h"
#include "youth_leagues.h"
#include "youth_leagues_runtime.h"
#include <stdlib.h>
#include "options.h"
#include "club_teams.h"
#include "season_change.h"
#include "season.h"
#include "club_organization.h"
/* A live division object exists only after the league selection is built. */
int youth_club_playable(unsigned club)
{
 /* Background nations also have competition objects; only SELECTED (bit 1)
  * requests playable youth preparation. */
 if(!club)return 0;
 if(club_youth_only(club))return 1;
 if(!playable_club_allowed(club))return 0;
 uint32_t nation=rd32(g_mem,club+0x53);
 if(!nation || !(g_mem[nation+0x11c]&2u))return 0;
 uint32_t div=rd32(g_mem,club+0x57),base=rd32(g_mem,0xae23d0u);
 uint32_t slots=rd32(g_mem,0xadadf8u),table=rd32(g_mem,0xadadfcu);
 if(!div || !base || div<base || (div-base)%0x6bu || !table)return 0;
 uint32_t id=rd32(g_mem,div);
 return id<slots && rd32(g_mem,table+id*4)!=0;
}
unsigned youth_team_for_club(unsigned club,int age)
{
 if(club_youth_only(club)){
  int y=rd16(g_mem,0xae2c92u),day=rd16(g_mem,0xae2c90u);int season=day>=(int)(youth_date(y,7,1)-youth_date(y,1,1))?y:y-1;
  return academy_category(season,y-age);
 }
 return options_bool(OPT_YOUTH_LEAGUES)?youth_squad_for_club(club,age):CLUB_FIRST;
}
unsigned youth_squad_for_club(unsigned club,int age)
{
 if(!options_enum(OPT_YOUTH_TEAMS)||club_youth_only(club)||!youth_club_playable(club))return CLUB_FIRST;
 unsigned n=(unsigned)options_enum(OPT_YOUTH_TEAMS),t=CLUB_RESERVES;
 for(unsigned i=0;i<n && i<4;i++)if(club_team_eligible(CLUB_U20+i,age))t=CLUB_U20+i;
 return t;
}
/* Playing clubs precede two national-team records per nation. Same database
 * boundary as roster_slots.c. Club nation +0x53: season_divisions.c evidence. */
int youth_leagues_sync(void)
{
 if(season_change_is_creating() || !options_bool(OPT_YOUTH_LEAGUES) || !options_enum(OPT_YOUTH_TEAMS))return 0;
 unsigned year=rd16(g_mem,0xae2c92u),day=rd16(g_mem,0xae2c90u);
 if(year<2 || year>32765 || day>=youth_date(year+1,1,1)-youth_date(year,1,1))return 0;
 unsigned season=day>=youth_date(year,7,1)-youth_date(year,1,1)?year:year-1;
 /* A custom May start is preseason of the selected first season, not a
  * request to create last year's youth championships. */
 if(season<(unsigned)season_start_year())season=(unsigned)season_start_year();
 if(youth_leagues_season()==season)return 1;
 uint32_t base=rd32(g_mem,0xae23b4u),n=rd32(g_mem,0xae235cu),nn=rd32(g_mem,0xae2350u),nations=rd32(g_mem,0xae23a8u);
 if(!base || !nations || (uint64_t)nn*2>=n || (uint64_t)base+(uint64_t)n*0x245>UINT32_MAX || (uint64_t)nations+(uint64_t)nn*0x122>UINT32_MAX)return 0;
 n-=2*nn;YouthEntrant *rows=malloc((size_t)n*sizeof *rows);if(!rows)return 0;
 uint32_t count=0;
 for(uint32_t i=0;i<n;i++){
  uint32_t c=base+i*0x245,np=rd32(g_mem,c+0x53);
  if(rd32(g_mem,c)!=i || np<nations || (np-nations)%0x122 || (np-nations)/0x122>=nn)continue;
  if(!youth_club_playable(c))continue;
  uint32_t nation=rd32(g_mem,np);if(nation>=nn)continue;
  rows[count++]=(YouthEntrant){i,nation};
 }
 int ok=youth_leagues_begin(season,rows,count);free(rows);return ok;
}
