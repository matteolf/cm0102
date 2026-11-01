/* Dynamic club membership, keyed by stable staff IDs rather than guest pointers.
 * Experimental storage core: diagnostic import exists, extended game slots do not. */
#ifndef CM_ROSTER_H
#define CM_ROSTER_H

#include <stddef.h>
#include <stdint.h>

#define ROSTER_NONE UINT32_MAX

typedef struct { uint32_t staff, club; } RosterMember;
typedef struct {
    RosterMember *members;       /* sorted by staff ID; each staff belongs to at most one club */
    size_t count, capacity;
} Roster;

typedef enum {
    ROSTER_OK, ROSTER_INVALID, ROSTER_EXISTS, ROSTER_NOT_FOUND,
    ROSTER_WRONG_CLUB, ROSTER_NO_MEMORY, ROSTER_BUFFER_SMALL
} RosterResult;

/* Zero-initialize before use. Do not copy a live Roster by value. */
void roster_destroy(Roster *r);
uint32_t roster_owner(const Roster *r, uint32_t staff);
size_t roster_count(const Roster *r, uint32_t club);
/* Always returns the full count. Copies at most room staff IDs in ascending order. */
size_t roster_list(const Roster *r, uint32_t club, uint32_t *out, size_t room);
RosterResult roster_add(Roster *r, uint32_t club, uint32_t staff);
RosterResult roster_remove(Roster *r, uint32_t club, uint32_t staff);
/* Checks ownership before changing it; a transfer cannot leave two memberships. */
RosterResult roster_transfer(Roster *r, uint32_t staff, uint32_t from, uint32_t to);

/* Versioned little-endian bytes, independent of native struct layout and pointers.
 * This is NOT the original .sav format. Archive hooks must be implemented separately.
 * encode with out=NULL queries the required size. Failures never modify the output
 * buffer; decode failures leave the destination roster unchanged. Input/output byte
 * buffers must not overlap the Roster or its members. */
RosterResult roster_encode(const Roster *r, uint8_t *out, size_t room, size_t *needed);
RosterResult roster_decode(Roster *r, const uint8_t *data, size_t size);

#endif
