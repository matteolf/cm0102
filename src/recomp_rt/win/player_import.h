#ifndef GOLD_PLAYER_IMPORT_H
#define GOLD_PLAYER_IMPORT_H
#include <stddef.h>
/* NULL until an explicit import has committed a catalogue. Never scans Seasons. */
const char *player_import_pack_path(void);
/* A batch commits together. 1 on success (including already imported archives),
 * 0 on failure; the previous catalogue remains usable. Paths are UTF-8. */
int player_import_archives(const char *const *paths, size_t count,
                           char *report, size_t report_room);
#endif
