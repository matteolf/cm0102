#ifndef GOLD_INTAKE_PREFERENCE_SORT_H
#define GOLD_INTAKE_PREFERENCE_SORT_H
#include <stdint.h>
void intake_preference_sort_begin(uint32_t manager,uint32_t staff_count);
void intake_preference_sort_scope(uint32_t staff);
void intake_preference_sort_end(void);
int intake_preference_sort_append(uint32_t base,uint32_t count,uint32_t width,uint32_t caller);
int intake_preference_delete_empty(uint32_t staff,uint32_t type,uint32_t caller);
#endif
