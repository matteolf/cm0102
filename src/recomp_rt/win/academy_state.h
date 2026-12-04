#ifndef GOLD_ACADEMY_STATE_H
#define GOLD_ACADEMY_STATE_H
#include <stdint.h>
typedef struct {uint32_t club,year,created,season;} AcademyYear;
extern AcademyYear *academies;
extern uint32_t academy_count,academy_capacity,academy_stamp;
void academy_reset(void);
uint32_t academy_tail_size(void);
void academy_tail_write(uint8_t *out);
int academy_tail_split(const uint8_t *in,uint32_t n,uint32_t *base);
int academy_tail_read(const uint8_t *in,uint32_t n,uint32_t base);
#endif
