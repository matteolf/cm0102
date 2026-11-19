#ifndef GOLD_ROLE_EDITOR_H
#define GOLD_ROLE_EDITOR_H
#include <stdint.h>
/* Roles: GK, SW, D, DM, M, AM, F, WB; lanes L, LC, C, RC, R. */
uint32_t role_editor_staff_for_data(uint32_t data);
int role_editor_raw_rating(uint32_t data,unsigned role,unsigned lane);
int role_editor_allowed(uint32_t staff,unsigned role,unsigned lane);
int role_editor_accepts(uint32_t staff,unsigned role,uint16_t mask);
int role_editor_rating(uint32_t staff,uint32_t data,unsigned role,uint16_t mask);
int role_editor_remove(uint32_t staff,unsigned role,unsigned lane); /* lane 5 = whole role, role 8 = whole side */
int role_editor_restore(uint32_t staff);
int role_editor_changed(uint32_t staff);
void role_editor_reset(void);
uint32_t role_editor_tail_size(void);
void role_editor_tail_write(uint8_t *out);
int role_editor_tail_split(const uint8_t *in,uint32_t n,uint32_t *base);
int role_editor_tail_read(const uint8_t *in,uint32_t n,uint32_t base);
#endif
