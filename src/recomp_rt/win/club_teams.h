/* Club-owned squads share player identities/contracts with their parent club.
 * First/reserves retain codes 0/1; youth codes never index original two-team arrays. */
#ifndef BOSMAN_CLUB_TEAMS_H
#define BOSMAN_CLUB_TEAMS_H
#include <stdint.h>
/* Staff assignments share the versioned save suffix but have a separate key
 * namespace, so a player/coach can have distinct playing and coaching squads. */
int club_staff_team_move(uint32_t club,uint32_t staff,unsigned team);
unsigned club_staff_team(uint32_t club,uint32_t staff);
enum { CLUB_FIRST, CLUB_RESERVES, CLUB_U20, CLUB_U18, CLUB_U16, CLUB_U14, CLUB_JUNIORES, CLUB_ACADEMY_U17, CLUB_ACADEMY_U16, CLUB_ACADEMY_U15, CLUB_ACADEMY_U14, CLUB_ACADEMY_U13, CLUB_ACADEMY_U12, CLUB_ACADEMY_U11, CLUB_ACADEMY_U10, CLUB_ACADEMY_U9, CLUB_ACADEMY_U8, CLUB_ACADEMY_U7, CLUB_ACADEMY_U6, CLUB_TEAMS };
const char *club_team_name(unsigned team);
int club_team_age_limit(unsigned team);
int club_team_eligible(unsigned team,int age);
void club_teams_reset(void);
int club_teams_reserve(uint32_t additional);
int club_team_assigned(uint32_t club,uint32_t staff,unsigned *team);
/* One explicit assignment per player/parent club, including main/reserves. */
int club_team_move(uint32_t club,uint32_t staff,unsigned team,int age);
/* Birthday promotion: next eligible older category, then reserves at age 20. */
unsigned club_team_current(uint32_t club,uint32_t staff,unsigned legacy,int age);
int club_team_has_assignments(uint32_t club);
/* Saved academy assignments survive a change of parent club. */
int club_team_has_academy_history(uint32_t staff);
int club_team_matches(uint32_t club,uint32_t staff,unsigned team,int age);
uint32_t club_teams_tail_size(void);
void club_teams_tail_write(uint8_t *out);
int club_teams_tail_split(const uint8_t *in,uint32_t size,uint32_t *base);
int club_teams_tail_read(const uint8_t *in,uint32_t size,uint32_t base);
int club_team_context_push(uint32_t home,uint32_t away,unsigned team);
void club_team_context_pop(void);
void club_team_context_reset(void);
void club_team_context_suspend(int entering);
unsigned club_team_context(uint32_t club);
unsigned club_team_context_side(uint32_t club);
#endif
