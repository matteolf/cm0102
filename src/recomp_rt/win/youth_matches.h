#ifndef BOSMAN_YOUTH_MATCHES_H
#define BOSMAN_YOUTH_MATCHES_H
#include "youth_leagues.h"
enum { YOUTH_MATCH_WAIT=0,YOUTH_MATCH_PLAYED=1,YOUTH_MATCH_SHORT=2,YOUTH_MATCH_FAILED=3,YOUTH_MATCH_BUSY=4 };
uint32_t youth_matches_today(void);
int youth_matches_play(const YouthFixture *fixture);
void youth_matches_day(void);
#endif
