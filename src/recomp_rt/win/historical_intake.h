#ifndef BOSMAN_HISTORICAL_INTAKE_H
#define BOSMAN_HISTORICAL_INTAKE_H
#include <stdint.h>
/* The catalogue is immutable input; acknowledgements belong to the save ledger. */
int historical_intake_prepare(const char *data_dir);
void historical_intake_before_id_pass(void);
void historical_intake_after_load(void);
uint32_t historical_intake_reserve_count(void);
void historical_intake_reset(void);
void historical_intake_day(void);
void historical_intake_new_game(void);
void historical_intake_loaded(void);
int historical_intake_regenerating(void);
#endif
