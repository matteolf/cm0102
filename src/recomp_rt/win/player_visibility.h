/* Real players become visible at 12, except active academy players from 5.
 * A saved academy assignment is retained when a player changes clubs. */
#ifndef GOLD_PLAYER_VISIBILITY_H
#define GOLD_PLAYER_VISIBILITY_H
#include "../rt.h"
#include "club_organization.h"

static inline int player_visibility_leap(int year)
{ return year % 4 == 0 && (year % 100 != 0 || year % 400 == 0); }

/* -1 means no validated real-player birthday (virtual/staff/unknown). */
static inline int player_exact_age(uint32_t staff)
{
    uint32_t base=rd32(g_mem,0xae23bcu),count=rd32(g_mem,0xae2364u);
    if(!base||staff<base||(staff-base)%110u||(staff-base)/110u>=count)return -1;
    uint32_t player=rd32(g_mem,staff+0x61u);
    if(!player||player==UINT32_MAX)return -1;
    int year=rd16(g_mem,0xae2c92u),day=(int16_t)rd16(g_mem,0xae2c90u);
    int born=rd16(g_mem,staff+0x12u),birthday=(int16_t)rd16(g_mem,staff+0x10u);
    if(year<1900||year>9999||day<0||day>=365+player_visibility_leap(year)||
       born<1800||born>9999||birthday<0||birthday>=365+player_visibility_leap(born))return -1;
    if(player_visibility_leap(born)&&!player_visibility_leap(year)&&birthday>=59)--birthday;
    else if(!player_visibility_leap(born)&&player_visibility_leap(year)&&birthday>=59)++birthday;
    int age=year-born-(day<birthday);
    return age<0?-2:age; /* unborn is not an unknown DOB */
}
static inline int player_academy_locked(uint32_t staff)
{
    int age=player_exact_age(staff);
    return age>=5&&age<12&&g_mem[staff+0x5f]==2&&
        (club_youth_only(rd32(g_mem,staff+0x39))||club_team_has_academy_history(rd32(g_mem,staff)));
}
static inline int player_is_visible(uint32_t staff)
{
    int age=player_exact_age(staff);
    return age==-1||age>=12||player_academy_locked(staff);
}
static inline int player_senior_eligible(uint32_t staff)
{return player_is_visible(staff)&&!player_academy_locked(staff);}

/* Select an Under team at the receiving club, respecting the configured
 * categories. If disabled, keep Under 20 available for these children only. */
static inline unsigned player_locked_team(uint32_t club,uint32_t staff)
{
    if(!player_academy_locked(staff)||club_youth_only(club)||rd32(g_mem,staff+0x39)!=club)return CLUB_TEAMS;
    int n=options_enum(OPT_YOUTH_TEAMS);
    unsigned last=n>0&&n<=4?CLUB_U20+(unsigned)n-1:CLUB_U20,t;
    if(club_team_assigned(rd32(g_mem,club),rd32(g_mem,staff),&t)&&t>=CLUB_U20&&t<=last)return t;
    return last;
}
static inline int player_sync_locked_team(uint32_t club,uint32_t staff)
{
    unsigned t=player_locked_team(club,staff);
    if(t==CLUB_TEAMS)return 1;
    unsigned old;
    if(club_team_assigned(rd32(g_mem,club),rd32(g_mem,staff),&old)&&old==t)return 1;
    return club_team_move(rd32(g_mem,club),rd32(g_mem,staff),t,player_exact_age(staff));
}
static inline unsigned player_squad_current(uint32_t club,uint32_t staff,unsigned legacy)
{
    unsigned t=player_locked_team(club,staff);
    return t!=CLUB_TEAMS?t:club_team_current(rd32(g_mem,club),rd32(g_mem,staff),legacy,(int16_t)rd16(g_mem,staff+0x18));
}
static inline int player_squad_matches(uint32_t club,uint32_t staff,unsigned team)
{
    if(player_academy_locked(staff)&&team<CLUB_U20)return 0;
    unsigned t=player_locked_team(club,staff);
    return t!=CLUB_TEAMS?t==team:club_team_matches(rd32(g_mem,club),rd32(g_mem,staff),team,(int16_t)rd16(g_mem,staff+0x18));
}
static inline int player_id_is_visible(uint32_t id)
{
    uint32_t base=rd32(g_mem,0xae23bcu),n=rd32(g_mem,0xae2364u);
    return !base||id>=n||player_is_visible(base+id*110u);
}
#endif
