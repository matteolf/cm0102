#ifndef BOSMAN_YOUTH_TACTICS_H
#define BOSMAN_YOUTH_TACTICS_H
#include <stdint.h>
#define YOUTH_SELECTION_SIZE 145u
#define YOUTH_TACTIC_SIZE 6371u
/* The original record: tactic s16, 20 IDs, captain, two playmakers,
 * 10 set-piece IDs, then 11 signed-byte shootout slots. IDs use UINT32_MAX. */
typedef struct {
 uint32_t club,team;
 uint8_t record[YOUTH_SELECTION_SIZE],undo[YOUTH_SELECTION_SIZE];
 int undo_valid;
 uint8_t *tactic;
} YouthTactics;
YouthTactics *youth_tactics_get(uint32_t club,unsigned team,int create);
void youth_tactics_reset(void);
uint32_t youth_record_id(const uint8_t *record,unsigned offset);
void youth_record_put(uint8_t *record,unsigned offset,uint32_t id);
void youth_tactics_remove(uint32_t club,uint32_t player);
int youth_tactics_block_set(YouthTactics *state,const uint8_t *block);
uint32_t youth_tactics_tail_size(void);
void youth_tactics_tail_write(uint8_t *out);
int youth_tactics_tail_split(const uint8_t *in,uint32_t n,uint32_t *base);
int youth_tactics_tail_read(const uint8_t *in,uint32_t n,uint32_t base);
#endif
