#ifndef GOLD_REGEN_ORIGIN_H
#define GOLD_REGEN_ORIGIN_H
#include <stdint.h>
void regen_origin_reset(void);
void regen_origin_capture(uint32_t staff,char name[128]);
void regen_origin_pool_record(uint32_t player,uint32_t staff);
const char *regen_origin_pool_name(uint32_t player);
void regen_origin_record(uint32_t staff,const char *name);
const char *regen_origin_name(uint32_t staff);
uint32_t regen_origin_tail_size(void);
void regen_origin_tail_write(uint8_t *out);
int regen_origin_tail_split(const uint8_t *in,uint32_t n,uint32_t *base);
int regen_origin_tail_read(const uint8_t *in,uint32_t n,uint32_t base);
#endif
