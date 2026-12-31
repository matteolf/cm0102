#include "club_teams.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
int main(void)
{
 for(unsigned t=0;t<CLUB_TEAMS;t++)assert(*club_team_name(t));
 assert(!club_team_eligible(CLUB_U14,14));assert(club_team_eligible(CLUB_U14,13));
 assert(!club_team_eligible(CLUB_U16,16));assert(club_team_eligible(CLUB_U16,15));
 assert(!club_team_eligible(CLUB_U18,18));assert(club_team_eligible(CLUB_U18,17));
 assert(!club_team_eligible(CLUB_U20,20));assert(club_team_eligible(CLUB_U20,19));
 assert(!club_team_eligible(CLUB_TEAMS,12));assert(!club_team_eligible(CLUB_U20,-1));
 assert(club_team_current(9,1,CLUB_RESERVES,17)==CLUB_RESERVES);
 assert(!club_team_has_assignments(9));
 /* Every directed move among all six squads for a player eligible for each. */
 for(unsigned from=0;from<CLUB_JUNIORES;from++)for(unsigned to=0;to<CLUB_JUNIORES;to++){
  assert(club_team_move(9,1,from,13));assert(club_team_move(9,1,to,13));
  assert(club_team_current(9,1,0,13)==to);
 }
 assert(club_team_move(9,1,CLUB_U14,13));
 assert(club_team_current(9,1,0,14)==CLUB_U16);
 assert(club_team_current(9,1,0,16)==CLUB_U18);
 assert(club_team_current(9,1,0,18)==CLUB_U20);
 assert(club_team_current(9,1,0,20)==CLUB_RESERVES);
 assert(!club_team_move(9,1,CLUB_U14,14));
 assert(club_team_current(9,1,0,13)==CLUB_U14);
 /* Stable IDs and separate parent/borrower club memberships. */
 for(unsigned i=1000;i>0;i--)assert(club_team_move(7,i,i%6,12));
 assert(club_team_move(8,1,CLUB_FIRST,35));assert(club_team_has_assignments(7));
 assert(club_team_current(8,1,1,35)==CLUB_FIRST);
 assert(club_staff_team_move(7,1,CLUB_U18));assert(club_staff_team(7,1)==CLUB_U18);assert(club_team_current(7,1,0,12)==1);
 uint32_t n=club_teams_tail_size();uint8_t *p=malloc(n+32);memset(p,0xa5,n+32);
 club_teams_tail_write(p+16);for(unsigned i=0;i<16;i++)assert(p[i]==0xa5 && p[n+16+i]==0xa5);
 uint32_t base;assert(club_teams_tail_split(p+16,n,&base) && base==0);
 club_teams_reset();assert(club_teams_tail_read(p+16,n,base));
 for(unsigned i=1;i<=1000;i++)assert(club_team_current(7,i,0,12)==i%6);assert(club_staff_team(7,1)==CLUB_U18);
 uint8_t *q=malloc(n);club_teams_tail_write(q);assert(!memcmp(q,p+16,n));
 p[30]^=1;assert(!club_teams_tail_split(p+16,n,&base));
 assert(club_team_current(7,1,0,12)==1); /* failed parse is not a mutation */
 club_teams_reset();assert(!club_teams_tail_size());
 assert(club_teams_tail_split((const uint8_t*)"oldsave",7,&base) && base==7);
 assert(club_teams_tail_read((const uint8_t*)"oldsave",7,base));
 free(p);free(q);puts("club teams: six squads, 36 directed moves, age boundaries/promotion, 1000 members, stable IDs, checksums and save roundtrip passed");
}
