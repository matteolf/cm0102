#ifndef RECOMP_HISTORICAL_CAPACITY_H
#define RECOMP_HISTORICAL_CAPACITY_H
#include <stdint.h>
/* Set before database allocation, including a saved-game load. Zero restores the original spare. */
int historical_capacity_prepare(uint32_t count);
uint32_t historical_capacity_extra(void);
void historical_capacity_tag(void);
#endif
