#ifndef CM_ROSTER_SLOTS_H
#define CM_ROSTER_SLOTS_H
#include <stddef.h>
#include <stdint.h>
uint32_t rt_club_roster_data(uint32_t club, uint32_t need_free);
uint32_t rt_club_roster_capacity(uint32_t club);
uint32_t rt_club_roster_count(uint32_t club);
void rt_club_roster_write(uint32_t club, uint32_t slot, uint32_t staff);
uint32_t rt_club_roster_limit(uint32_t club, uint32_t prospective_count);
void rt_club_roster_promote(uint32_t club, uint32_t staff);
size_t rt_club_roster_list(uint32_t club, uint32_t *out, size_t room);
void rt_club_roster_reset(void);
void rt_club_roster_freeze(int entering);
/* Both boundaries discard derived vectors: contract links become authoritative
 * after new-game construction, including parent membership of loans. */
void rt_club_roster_creating(int entering);
/* Temporary match-only view; never mutates the canonical extended vectors. */
int rt_club_roster_match_begin(uint32_t home,uint32_t away);
void rt_club_roster_match_end(void);
#endif
