#ifndef GOLD_PLAYER_IMPORT_H
#define GOLD_PLAYER_IMPORT_H
#include <stddef.h>
#include "historical_legends.h"
/* Shared persisted-pack limit; independent of active players in a career. */
#define PLAYER_IMPORT_MIN_BIRTH_YEAR 1800u
#define PLAYER_IMPORT_MAX_PLAYERS 2000000u
/* NULL until an explicit import has committed a catalogue. Never scans Seasons. */
const char *player_import_pack_path(void);
const char *player_import_historical_pack_path(void);
/* Successful and rejected source outcomes commit together. Invalid ZIPs do not
 * discard other sources. 0 on transaction failure; prior generation survives.
 * Paths are UTF-8. CSV corrections are atomic and never modify a career. */
int player_import_archives(const char *const *paths, size_t count,
                           char *report, size_t report_room);
int player_import_csv(const char *path,char *report,size_t room);
int player_import_export_csv(char *report,size_t room);
int player_import_folder(char *out,size_t room);
int player_import_prepare_catalog(char *report,size_t room);
int player_import_compact(char *report,size_t room);
int player_import_remove_existing(const char *base_dir,char *report,size_t room);
int player_import_repair_clubs(char *report,size_t room);
int player_import_consolidate(char *report,size_t room);
int player_import_prune_obsolete(char *report,size_t room);
int player_import_prune_bundle(const char *bundle,char *report,size_t room);
int player_import_bundle_pending(void);
int player_import_historical_installed(void);
int player_import_install_all_bundles(char *report,size_t room);
int player_import_merge_historical_clubs(const char *incoming,const char *installed);
int player_import_install_bundle(const char *bundle,char *report,size_t room);
void player_import_history(char *out,size_t room);
#endif
