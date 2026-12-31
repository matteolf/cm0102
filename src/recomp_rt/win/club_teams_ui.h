#ifndef BOSMAN_CLUB_TEAMS_UI_H
#define BOSMAN_CLUB_TEAMS_UI_H
#include <stdint.h>
void club_teams_open(uint32_t club);
void club_teams_open_group(uint32_t club,unsigned team);
void club_teams_open_category(uint32_t club,unsigned team);
void club_teams_selector_widget_before(void);
void club_teams_ui_build(uint32_t club,int top);
int club_teams_ui_input(uint32_t club,uint32_t widget);
#endif
