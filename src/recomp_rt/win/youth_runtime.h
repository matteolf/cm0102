#ifndef BOSMAN_YOUTH_RUNTIME_H
#define BOSMAN_YOUTH_RUNTIME_H
#include <stdint.h>
int youth_context_begin(uint32_t home,uint32_t away,unsigned team);
void youth_context_end(void);
unsigned youth_context_team(uint32_t club);
void youth_runtime_reset(void);
/* Returns 1 after handling the original setter's return/stack itself. */
int youth_selection_set_hook(void);
int club_team_move_guest(uint32_t club,uint32_t staff,unsigned team);
#endif
