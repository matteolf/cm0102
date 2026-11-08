#ifndef GOLD_YOUTH_CLUB_SCREEN_H
#define GOLD_YOUTH_CLUB_SCREEN_H
#include <stdint.h>
void youth_club_open(uint32_t club,unsigned team);
/* Read-only UI scope; never kept active between screen callbacks. */
unsigned youth_club_screen_team(uint32_t club);
uint32_t youth_club_heading(uint32_t original);
void youth_club_selector_prepare(void);
#endif
