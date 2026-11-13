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
/* New-game roster snapshot. Pending people already own fixed staff/player IDs. */
void intake_ledger_seal(void);
int intake_ledger_sealed(void);
int intake_ledger_stage(const uint8_t identity[32],uint32_t staff,uint32_t player,uint32_t club,uint32_t nation,unsigned born,unsigned day);
int intake_ledger_pending(uint32_t index,uint32_t *staff,uint32_t *player,uint32_t *club,uint32_t *nation,unsigned *born,unsigned *day);
void intake_ledger_activate(uint32_t index);
uint32_t intake_ledger_tail_size(void);
void intake_ledger_tail_write(uint8_t *out);
int intake_ledger_tail_split(const uint8_t *in,uint32_t n,uint32_t *base);
int intake_ledger_tail_read(const uint8_t *in,uint32_t n,uint32_t base);
#endif
