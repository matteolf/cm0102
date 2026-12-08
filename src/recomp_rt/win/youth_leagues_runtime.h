#ifndef BOSMAN_YOUTH_LEAGUES_RUNTIME_H
#define BOSMAN_YOUTH_LEAGUES_RUNTIME_H
int youth_leagues_sync(void);
int youth_club_playable(unsigned club);
unsigned youth_team_for_club(unsigned club, int age);
unsigned youth_squad_for_club(unsigned club, int age);
#endif
