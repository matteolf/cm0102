#pragma once
#include <stdint.h>
/* Shared native profile Actions menu, including explicit youth destinations. */
int player_actions_before_poll(uint32_t ret,uint32_t display);
int player_actions_area_before(void);
void player_actions_area_after(int candidate);
