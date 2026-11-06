#ifndef BOSMAN_YOUTH_LEAGUES_UI_H
#define BOSMAN_YOUTH_LEAGUES_UI_H
#include <stdint.h>
int youth_leagues_ui_build(uint32_t club,unsigned team,unsigned mode,int top);
int youth_leagues_ui_input(uint32_t club,unsigned team,uint32_t id,uint32_t value,int managed);
#endif
