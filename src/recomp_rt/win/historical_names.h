#ifndef RECOMP_HISTORICAL_NAMES_H
#define RECOMP_HISTORICAL_NAMES_H
#include <stddef.h>
/* Original database encoding (Windows-1252), at most 50 bytes per nonempty name. */
typedef struct { const char *first, *last, *common; } HistoricalNameRequest;
/* After season_records_before_load(), before original database allocation. Disk files are unchanged.
 * Returns new canonical names, or -1. On failure no virtual file is registered. */
int historical_names_prepare(const char *dir, const HistoricalNameRequest *requests, size_t count,
                             char *error, size_t error_room);
/* Use up to three threads for separate name tables on a cache miss. */
int historical_names_prepare_parallel(const char *dir, const HistoricalNameRequest *requests, size_t count,
                                      char *error, size_t error_room, unsigned workers);
/* New game only, immediately after original database read, before manager creation. */
void historical_names_after_load(void);
/* Prepare immutable cache without publishing virtual files or touching guest data. */
int historical_names_prebuild(const char *dir,const HistoricalNameRequest *requests,size_t count,char *error,size_t room);
int historical_names_cache_hit(void);
/* Call after win_memory_files_clear(), never while the original still reads a virtual file. */
void historical_names_release(void);
#endif
