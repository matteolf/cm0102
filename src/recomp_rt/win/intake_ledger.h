#ifndef BOSMAN_INTAKE_LEDGER_H
#define BOSMAN_INTAKE_LEDGER_H
#include <stdint.h>
/* Stable catalogue SHA-256 identities, independent of recyclable live staff IDs.
 * Reserve BEFORE changing the world, then record only after successful insertion.
 * A retired/recycled staff ID never makes an identity eligible a second time. */
void intake_ledger_reset(void);
uint32_t intake_ledger_count(void);
int intake_ledger_find(const uint8_t identity[32],uint32_t *staff);
int intake_ledger_reserve(uint32_t additional);
int intake_ledger_record(const uint8_t identity[32],uint32_t staff);
void intake_ledger_backfill_start(void);
int intake_ledger_backfill_take(uint32_t *batch);
void intake_ledger_backfill_complete(void);
uint32_t intake_ledger_tail_size(void);
void intake_ledger_tail_write(uint8_t *out);
int intake_ledger_tail_split(const uint8_t *in,uint32_t n,uint32_t *base);
int intake_ledger_tail_read(const uint8_t *in,uint32_t n,uint32_t base);
#endif
