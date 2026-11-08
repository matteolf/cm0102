#ifndef RECOMP_HISTORICAL_CAPACITY_H
#define RECOMP_HISTORICAL_CAPACITY_H
#include <stdint.h>
/* Set before database allocation, including a saved-game load. Zero restores the original spare. */
int historical_capacity_prepare(uint32_t count);
uint32_t historical_capacity_extra(void);
void historical_capacity_tag(void);
/* Reserved people are not non-playing staff. Drop their unused backing links
 * before compaction/save; never touch a real player or employed staff member. */
uint32_t historical_capacity_detach_unused(void);
int rt_historical_slot_unused(uint32_t staff);
uint32_t historical_retirements_prune(uint32_t manager);
#endif
