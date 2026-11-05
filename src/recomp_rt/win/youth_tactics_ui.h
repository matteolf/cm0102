#ifndef BOSMAN_YOUTH_TACTICS_UI_H
#define BOSMAN_YOUTH_TACTICS_UI_H
#include <stdint.h>
int youth_tactics_ui_build(uint32_t club,unsigned team,unsigned mode,int top,int managed);
int youth_tactics_ui_input(uint32_t club,unsigned team,uint32_t id,uint32_t data,int managed);
#endif
