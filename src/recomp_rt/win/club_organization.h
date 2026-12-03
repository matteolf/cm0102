#ifndef GOLD_CLUB_ORGANIZATION_H
#define GOLD_CLUB_ORGANIZATION_H
#include "../rt.h"
#include "club_aliases.h"
#include "club_teams.h"
#include "options.h"
#include <string.h>
enum { ORG_NATIVE, ORG_PROFESSIONAL, ORG_SEMI_PROFESSIONAL, ORG_AMATEUR, ORG_YOUTH_ONLY };
/* Classification is separate from original native club flags. Never relabel
 * an unknown club as professional merely because it has a first team. */
static inline unsigned club_organization(uint32_t club)
{
 uint32_t base=rd32(g_mem,0xae23b4u),n=rd32(g_mem,0xae235cu);
 if(!base||club<base||(club-base)%581u||(club-base)/581u>=n)return ORG_NATIVE;
 uint32_t nb=rd32(g_mem,0xae23a8u),nn=rd32(g_mem,0xae2350u),nation=rd32(g_mem,club+0x53);
 if(!nb||!nn||!nation)return ORG_NATIVE;
 if(nation<nn)nation=nb+nation*290u;
 if(nation<nb||(nation-nb)%290u||(nation-nb)/290u>=nn)return ORG_NATIVE;
 const char *country=(char*)g_mem+nation+4;
 if(strcmp(country,"Italy")&&strcmp(country,"Italia"))return ORG_NATIVE;
 char key[52];gold_club_parent_key((char*)g_mem+club+4,key);
 if(!strcmp(key,"ponte2000"))return ORG_YOUTH_ONLY;
 if(!strcmp(key,"chiesinauzzanese"))return ORG_AMATEUR;
 return ORG_NATIVE;
}
static inline int club_youth_only(uint32_t club){return club_organization(club)==ORG_YOUTH_ONLY;}
/* The sporting season, not today's birthday, chooses the FIGC birth cohort. */
static inline int academy_juniores_max_cohort(void){int p=options_enum(OPT_ACADEMY_JUNIORES);return p==1?18:p==2?19:20;}
static inline unsigned academy_juniores_overage_limit(void){int p=options_enum(OPT_ACADEMY_JUNIORES);return p==1?0u:p==2?3u:4u;}
static inline int academy_season(int year,int month){return month>=7?year:year-1;}
static inline unsigned academy_category(int season,int born)
{
 int cohort=season-born;
 if(cohort<5)return CLUB_TEAMS;
 if(cohort<=5)return CLUB_ACADEMY_U6;
 if(cohort<=6)return CLUB_ACADEMY_U7;
 if(cohort<=7)return CLUB_ACADEMY_U8;
 if(cohort<=8)return CLUB_ACADEMY_U9;
 if(cohort<=9)return CLUB_ACADEMY_U10;
 if(cohort<=10)return CLUB_ACADEMY_U11;
 if(cohort<=11)return CLUB_ACADEMY_U12;
 if(cohort<=12)return CLUB_ACADEMY_U13;
 if(cohort<=13)return CLUB_ACADEMY_U14;
 if(cohort<=14)return CLUB_ACADEMY_U15;
 if(cohort<=15)return CLUB_ACADEMY_U16;
 if(cohort<=16)return CLUB_ACADEMY_U17;
 if(cohort<=academy_juniores_max_cohort())return CLUB_JUNIORES; /* Selected U19 profile, including permitted overage. */
 return CLUB_TEAMS;
}
static inline int academy_team_enabled(uint32_t club,unsigned team)
{return club_youth_only(club)?team>=CLUB_JUNIORES&&team<CLUB_TEAMS:team<CLUB_JUNIORES;}
static inline int academy_player_eligible(uint32_t club,unsigned team,uint32_t person)
{
 if(!club_youth_only(club))return 1;
 if(team<CLUB_JUNIORES||team>=CLUB_TEAMS)return 0;
 int y=rd16(g_mem,0xae2c92u),day=rd16(g_mem,0xae2c90u),leap=y%4==0&&(y%100!=0||y%400==0);
 int season=day>=181+leap?y:y-1,born=rd16(g_mem,person+18),age=(int16_t)rd16(g_mem,person+24),cohort=season-born;
 if(team==CLUB_JUNIORES)return age>=15&&cohort<=academy_juniores_max_cohort();
 if(team==CLUB_ACADEMY_U17)return age>=14&&cohort>=13&&cohort<=16;
 if(team==CLUB_ACADEMY_U16)return age>=14&&cohort>=13&&cohort<=15;
 if(team==CLUB_ACADEMY_U15)return age>=12&&cohort>=12&&cohort<=14;
 if(team==CLUB_ACADEMY_U14)return age>=12&&cohort>=12&&cohort<=13;
 /* Small-sided cohorts are not promoted on their birthday. */
 int target=5+(CLUB_ACADEMY_U6-team);
 return age>=5&&(cohort==target||(team==CLUB_ACADEMY_U6&&cohort==4&&day>=166+leap&&day<181+leap));
}
/* Provisional generated people are recognised by their saved squad assignment,
 * rather than lowering the real-player intake threshold for the whole game. */
void academy_day(void);
void academy_new_game(void);
void academy_reset(void);
uint32_t academy_tail_size(void);
void academy_tail_write(uint8_t *out);
int academy_tail_split(const uint8_t *in,uint32_t n,uint32_t *base);
int academy_tail_read(const uint8_t *in,uint32_t n,uint32_t base);
int academy_contract_offer(uint32_t terms);
#endif
