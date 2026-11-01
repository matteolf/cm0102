/* Read-only import of active playing club links from the original's guest memory.
 * Main contract ownership and national-team selections are separate relations. */
#ifndef CM_ROSTER_GAME_H
#define CM_ROSTER_GAME_H

#include "roster.h"

RosterResult roster_import_game(Roster *out, const uint8_t *memory, uint64_t memory_size);

/* Diagnostic shadow only, populated after the original join/leave calls when
 * RECOMP_ROSTER_SHADOW=1. It does not provide extended slots to the game. */
uint32_t rt_roster_shadow_owner(uint32_t staff_id);

#endif
