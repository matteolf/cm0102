#ifndef RECOMP_PLAYABLE_DIVISIONS_H
#define RECOMP_PLAYABLE_DIVISIONS_H

#include <stdint.h>

void playable_divisions_reset(void);
void playable_divisions_scan(unsigned year);
unsigned playable_divisions_count(uint32_t nation);
uint32_t playable_division_next(uint32_t nation, uint32_t first);
int playable_division_allowed(uint32_t nation, uint32_t record);
int playable_division_toggle(uint32_t nation, uint32_t record, int only);
void playable_division_validate(uint32_t nation);
int playable_club_allowed(uint32_t club);
int rt_playable_match_background(uint32_t fixture);

uint32_t playable_divisions_tail_size(void);
void playable_divisions_tail_write(uint8_t *out);
int playable_divisions_tail_read(const uint8_t *in, uint32_t size, uint32_t *base);

#endif
