/* Reconstruct club roster membership from the original guest tables.
 * A player on loan can belong to two rosters: parent and borrowing club.
 * This API emits pairs and deliberately does not use the unique-owner map. */
#ifndef CM_ROSTER_REBUILD_H
#define CM_ROSTER_REBUILD_H

#include <stdint.h>

typedef int (*RosterRebuildEmit)(uint32_t club_id, uint32_t staff_pointer, void *context);
typedef enum {
    ROSTER_REBUILD_OK = 0,
    ROSTER_REBUILD_INVALID,
    ROSTER_REBUILD_NO_MEMORY,
    ROSTER_REBUILD_EMIT_FAILED
} RosterRebuildResult;

/* Emits every distinct (club, staff pointer) pair, preserving the legacy slot
 * order first and then appending derived members in staff-row order. National
 * sides are excluded. Legacy slots preserve virtual players as well.
 *
 * All source validation/allocation finishes before the first callback. A
 * callback returning nonzero stops emission with EMIT_FAILED; the caller must
 * build into temporary vectors and commit only after OK for atomic rebuilding.
 * Call only while guest links are pointers (never during save's ID conversion).
 * A missing contract manager/rows means contracts are not initialised yet:
 * legacy slots and active staff links are still emitted. */
RosterRebuildResult roster_rebuild(const uint8_t *memory, uint64_t memory_size,
                                  RosterRebuildEmit emit, void *context);

/* Live transfer processing may expose stale or unfinished loan associations.
 * Keep validated active membership and valid loan parents; omit only an invalid
 * inferred parent. Unlike the strict diagnostic API above, one bad optional
 * association must not truncate every club to its legacy 50-slot cache.
 * Structural bounds and row IDs remain strict. No contracts are changed. */
RosterRebuildResult roster_rebuild_live(const uint8_t *memory, uint64_t memory_size,
                                       RosterRebuildEmit emit, void *context);

/* New-game construction can expose a contract manager before staff contract
 * indices have been filled. Preserve legacy slots, active links and every valid
 * loan parent, but defer unresolved contract associations until creation ends.
 * Structural bounds and club/staff row IDs remain strictly checked. */
RosterRebuildResult roster_rebuild_during_creation(const uint8_t *memory, uint64_t memory_size,
                                                  RosterRebuildEmit emit, void *context);

#endif
