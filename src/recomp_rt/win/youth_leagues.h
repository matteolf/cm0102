#ifndef BOSMAN_YOUTH_LEAGUES_H
#define BOSMAN_YOUTH_LEAGUES_H
#include <stddef.h>
#include <stdint.h>
#define YOUTH_GROUP_SIZE 16u
#define YOUTH_NO_GROUP UINT32_MAX
typedef struct { uint32_t club,nation; } YouthEntrant;
typedef struct { uint32_t nation,count,clubs[YOUTH_GROUP_SIZE]; } YouthLeague;
typedef struct {
 uint32_t group,team,round,pair,home,away,date;
 int played,home_goals,away_goals;
 uint32_t played_date;
} YouthFixture;
typedef struct {
 uint32_t club,played,won,drawn,lost,goals_for,goals_against,points;
} YouthStanding;
/* A native competition namespace: never masquerades as an original senior
 * competition/fixture ID. Dates are Gregorian days since 1 January year 1. */
uint32_t youth_date(unsigned year,unsigned month,unsigned day);
void youth_date_parts(uint32_t date,unsigned *year,unsigned *month,unsigned *day);
int youth_leagues_begin(unsigned season,const YouthEntrant *clubs,size_t count);
void youth_leagues_reset(void);
unsigned youth_leagues_season(void);
uint32_t youth_leagues_count(void);
const YouthLeague *youth_league(uint32_t group);
uint32_t youth_league_find(uint32_t club);
unsigned youth_league_rounds(uint32_t group);
int youth_league_fixture(uint32_t group,unsigned team,unsigned round,unsigned pair,YouthFixture *out);
int youth_league_record(const YouthFixture *fixture,unsigned home_goals,unsigned away_goals);
int youth_league_record_on(const YouthFixture *fixture,unsigned home_goals,unsigned away_goals,uint32_t date);
unsigned youth_league_table_view(uint32_t group,unsigned team,unsigned venue,YouthStanding out[YOUTH_GROUP_SIZE]);
unsigned youth_league_table(uint32_t group,unsigned team,YouthStanding out[YOUTH_GROUP_SIZE]);
uint32_t youth_leagues_tail_size(void);
void youth_leagues_tail_write(uint8_t *out);
int youth_leagues_tail_split(const uint8_t *in,uint32_t n,uint32_t *base);
int youth_leagues_tail_read(const uint8_t *in,uint32_t n,uint32_t base);
#endif
