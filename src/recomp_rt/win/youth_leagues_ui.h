#ifndef BOSMAN_YOUTH_LEAGUES_UI_H
#define BOSMAN_YOUTH_LEAGUES_UI_H
#include <stdint.h>
int youth_leagues_ui_build_panel(uint32_t club,unsigned team,unsigned mode,int top,int bottom);
int youth_leagues_ui_build(uint32_t club,unsigned team,unsigned mode,int top);
int youth_leagues_competition_build(uint32_t club,unsigned team,unsigned mode,int top,unsigned filter);
void youth_competition_open(uint32_t club,unsigned team);
void youth_under_calendar_print(uint32_t club,unsigned team);
void youth_competition_open_fixture(uint32_t club,unsigned team,uint32_t key);
int youth_leagues_ui_input(uint32_t club,unsigned team,uint32_t id,uint32_t value,int managed);
#endif
