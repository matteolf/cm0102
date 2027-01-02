#ifndef GOLD_PLAYER_MARKET_H
#define GOLD_PLAYER_MARKET_H
#include <stdint.h>
enum { PLAYER_MARKET_TRANSFER, PLAYER_MARKET_LOAN };
int player_market_can_offer(uint32_t person);
int player_market_offer(uint32_t person,unsigned kind);
void player_market_poll(uint32_t ret);
void player_market_reset(void);
uint32_t player_market_tail_size(void);
void player_market_tail_write(uint8_t *out);
int player_market_tail_split(const uint8_t *in,uint32_t n,uint32_t *base);
int player_market_tail_read(const uint8_t *in,uint32_t n,uint32_t base);
/* Called only at the original AI's final random loan-attempt gate. */
int rt_market_transfer_chance(uint32_t person,uint32_t buyer,uint32_t roll,uint32_t threshold);
int rt_market_loan_chance(uint32_t person,uint32_t buyer,uint32_t roll,uint32_t threshold);
#endif
