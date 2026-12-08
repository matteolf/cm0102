#ifndef BOSMAN_HISTORICAL_INTAKE_H
#define BOSMAN_HISTORICAL_INTAKE_H
#include <stdint.h>
/* Processed files seed new careers. Main-idle recovery can add missing eligible
 * people to reserved live rows; existing IDs, employment and development remain. */
void historical_intake_date_shifts(int source_birth,int game_birth,int game_joined);
int historical_intake_prepare(const char *data_dir,int start_screen);
/* Pre-game worker: immutable name preparation only, no guest table allocation. */
int historical_intake_prebuild(const char *data_dir,char *report,unsigned room);
/* After a successful manual import, before any new database load. Refuses a
 * live/partly loaded world. Does not alter the saved identity ledger. */
int historical_intake_reload(void);
/* Changes only after a successful explicit reload. A retained start-screen
 * database must be reloaded when its generation differs. */
uint32_t historical_intake_generation(void);
void historical_intake_before_id_pass(void);
void historical_intake_after_load(void);
uint32_t historical_intake_reserve_count(void);
void historical_intake_reset(void);
void historical_intake_day(void);
void historical_intake_clubs_changed(void);
void historical_intake_new_game(void);
void historical_intake_loaded(void);
void historical_intake_reconcile_poll(uint32_t ret);
void historical_intake_loading(int active);
/* Nestable guard: no idle recovery while native simulation/save callbacks hold references. */
void historical_intake_processing(int active);
int historical_intake_regenerating(void);
/* Native new-career loading panel, using the original progress renderer. */
void historical_intake_progress(uint32_t step, uint32_t total);

#endif
