#ifndef GOLD_SHORTLIST_WORK_H
#define GOLD_SHORTLIST_WORK_H
#include <stdint.h>
void shortlist_work_reset(uint32_t manager);
int shortlist_work_defer(uint32_t manager, uint32_t club);
uint64_t gold_shortlist_window(uint32_t club, uint32_t category, uint32_t side, uint32_t total);
void shortlist_work_search_begin(void);
void shortlist_work_search_end(uint32_t club, uint32_t slot);
uint32_t gold_shortlist_index(uint32_t index);
void shortlist_work_continue(void);
int shortlist_work_may_search(uint32_t club);
void shortlist_work_turn(void);
void shortlist_work_retry(uint32_t club);
#endif
