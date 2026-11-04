#ifndef BOSMAN_TRAINING_ASSIGNMENTS_H
#define BOSMAN_TRAINING_ASSIGNMENTS_H
#include <stdint.h>
int coach_assignment_get(uint32_t club, uint32_t staff, uint8_t *mask);
int coach_assignment_set(uint32_t club, uint32_t staff, uint8_t mask);
void coach_assignment_reset(void);
uint32_t rt_training_coach_part_size(void);
void rt_training_coach_part_write(uint8_t *out);
int rt_training_coach_part_read(const uint8_t *in, uint32_t size);
uint32_t coach_assignment_tail_size(void);
void coach_assignment_tail_write(uint8_t *out);
int coach_assignment_tail_split(const uint8_t *in, uint32_t size, uint32_t *base);
int coach_assignment_tail_read(const uint8_t *in, uint32_t size, uint32_t base);
#endif
