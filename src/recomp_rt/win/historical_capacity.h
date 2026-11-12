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
void historical_retirement_index_begin(uint32_t manager);
void historical_retirement_index_end(void);
/* -1 requests the original search; otherwise returns its first matching row,
 * or the current queue length when the person is absent. */
int32_t historical_retirement_index_find(uint32_t manager,uint32_t staff_id);
#endif
