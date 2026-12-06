/* A saved game that lacks a key competition name (0.6.1 item 10).
 *
 * set_key_ids 0x601a40 runs at every load of the data, also of a saved game (0x52d8fa in database_load
 * 0x528540). With the English names it calls match_club_comp_key_id 0x60efd0 for each club comp record and then
 * each nation comp record (the loop at 0x60425d, record +4) and stores the record in the key id of the first equal
 * name (_stricmp, ASCII case only). After the chains it checks the key ids (0x6043ac..0x60ba80: cmp [id], -1) and
 * shows the box "v3.9.68 index..cpp 5809" for each one that no record set. Then the load goes on with that id
 * at -1.
 *
 * A season game changes competition names, and the season part of its saves keeps the name in the data
 * (season_change_rename, season_change.h). A save that holds the renamed records without its part (in 0.6.0 a
 * crash after the rename of the save and before the part went in, items 4 and 10) cannot give the names back,
 * so its load stops at that box. The load refuses such a save before any code of the original runs
 * (season.c load_game), with a message that tells the player to load an earlier save.
 *
 * The names in another language: set_key_ids then matches the English names of eng.lng (0x603c52..0x603c89),
 * which no rename changes, so the check is only for the English names (season.c). */
#include "season_load_check.h"
#include "startup_workers.h"
#include <stdlib.h>

#include <string.h>
#include <strings.h>

int key_comp_entry_count(void);                     /* src/cm3/key_comp_names.c */
uint32_t key_comp_entry(int i, int *slot, int *slot2);
int key_id_reported(int slot);

#define MAX_SLOTS 2048

typedef struct {
    const char *key;
    int slot[2];
    int hit;
} KeyCheck;

typedef struct {
    const char *const *names;
    int count;
    KeyCheck *keys;
} SaveChecks;

static void scan_keys(void *context, size_t first, size_t end)
{
    const SaveChecks *checks = context;
    for (size_t i = first; i < end; i++) {
        KeyCheck *entry = &checks->keys[i];
        for (int r = 0; entry->key && !entry->hit && r < checks->count; r++)
            entry->hit = !strcasecmp(checks->names[r], entry->key);
    }
}

static void record_key(const KeyCheck *entry, unsigned char *wanted, unsigned char *found)
{
    for (unsigned k = 0; k < 2; k++) {
        int id = entry->slot[k];
        if (id < 0 || id >= MAX_SLOTS || !key_id_reported(id)) continue;
        wanted[id] = 1;
        if (entry->hit) found[id] = 1;
    }
}

int season_key_comps_missing(const char *const *names, int count,
                             const char *(*name_at)(uint32_t), unsigned workers)
{
    unsigned char wanted[MAX_SLOTS] = {0}, found[MAX_SLOTS] = {0};
    int entries = key_comp_entry_count();
    KeyCheck *keys = calloc((size_t)entries, sizeof *keys);
    SaveChecks checks = {names, count, keys};
    for (int i = 0; i < entries; i++) {
        KeyCheck entry = {0};
        entry.key = name_at(key_comp_entry(i, &entry.slot[0], &entry.slot[1]));
        if (keys) { keys[i] = entry; continue; }
        /* The compatibility check must still run if the work array could not be allocated. */
        SaveChecks single = {names, count, &entry};
        scan_keys(&single, 0, 1);
        record_key(&entry, wanted, found);
    }
    if (keys) {
        startup_worker_ranges(workers, (size_t)entries, scan_keys, &checks);
        for (int i = 0; i < entries; i++) record_key(&keys[i], wanted, found);
        free(keys);
    }
    int missing = 0;
    for (int i = 0; i < MAX_SLOTS; i++) missing += wanted[i] && !found[i];
    return missing;
}
