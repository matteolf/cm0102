#ifndef GOLD_HIDDEN_SEARCH_H
#define GOLD_HIDDEN_SEARCH_H
#include <stdint.h>
#define HIDDEN_SEARCH_COUNT 13u
unsigned hidden_search_epoch(void);
void hidden_search_reset(void);
void hidden_search_get(uint32_t owner,unsigned slot,uint16_t out[HIDDEN_SEARCH_COUNT]);
void hidden_search_set(uint32_t owner,unsigned slot,const uint16_t in[HIDDEN_SEARCH_COUNT]);
unsigned hidden_search_limit(unsigned field);
const char *hidden_search_label(unsigned field);
int hidden_search_matches_for(uint32_t owner,unsigned slot,uint32_t staff,int non_player);
int hidden_search_matches(uint32_t owner,unsigned slot,uint32_t staff);
uint32_t hidden_search_tail_size(void);
void hidden_search_tail_write(uint8_t *out);
int hidden_search_tail_split(const uint8_t *in,uint32_t n,uint32_t *base);
int hidden_search_tail_read(const uint8_t *in,uint32_t n,uint32_t base);
void hidden_search_area_before(void);
#endif
