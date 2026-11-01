#include "roster.h"

#include <stdlib.h>
#include <string.h>

static const uint8_t magic[8] = {'B', 'E', 'R', 'O', 'S', 'T', '0', '1'};

static size_t find(const Roster *r, uint32_t staff)
{
    size_t lo = 0, hi = r->count;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (r->members[mid].staff < staff) lo = mid + 1;
        else hi = mid;
    }
    return lo;
}

void roster_destroy(Roster *r)
{
    free(r->members);
    memset(r, 0, sizeof *r);
}

uint32_t roster_owner(const Roster *r, uint32_t staff)
{
    size_t i = find(r, staff);
    return i < r->count && r->members[i].staff == staff ? r->members[i].club : ROSTER_NONE;
}

size_t roster_list(const Roster *r, uint32_t club, uint32_t *out, size_t room)
{
    size_t count = 0;
    for (size_t i = 0; i < r->count; i++) {
        if (r->members[i].club != club) continue;
        if (out && count < room) out[count] = r->members[i].staff;
        count++;
    }
    return count;
}

size_t roster_count(const Roster *r, uint32_t club)
{
    return roster_list(r, club, NULL, 0);
}

RosterResult roster_add(Roster *r, uint32_t club, uint32_t staff)
{
    if (club == ROSTER_NONE || staff == ROSTER_NONE) return ROSTER_INVALID;
    size_t i = find(r, staff);
    if (i < r->count && r->members[i].staff == staff) return ROSTER_EXISTS;
    if (r->count == r->capacity) {
        size_t max = SIZE_MAX / sizeof *r->members;
        if (r->count == max) return ROSTER_NO_MEMORY;
        size_t cap = r->capacity ? r->capacity : (max < 16 ? max : 16);
        if (cap <= r->count) cap = cap > max / 2 ? max : cap * 2;
        RosterMember *p = realloc(r->members, cap * sizeof *p);
        if (!p) return ROSTER_NO_MEMORY;
        r->members = p;
        r->capacity = cap;
    }
    memmove(r->members + i + 1, r->members + i, (r->count - i) * sizeof *r->members);
    r->members[i] = (RosterMember){staff, club};
    r->count++;
    return ROSTER_OK;
}

RosterResult roster_remove(Roster *r, uint32_t club, uint32_t staff)
{
    if (club == ROSTER_NONE || staff == ROSTER_NONE) return ROSTER_INVALID;
    size_t i = find(r, staff);
    if (i == r->count || r->members[i].staff != staff) return ROSTER_NOT_FOUND;
    if (r->members[i].club != club) return ROSTER_WRONG_CLUB;
    memmove(r->members + i, r->members + i + 1, (r->count - i - 1) * sizeof *r->members);
    r->count--;
    return ROSTER_OK;
}

RosterResult roster_transfer(Roster *r, uint32_t staff, uint32_t from, uint32_t to)
{
    if (staff == ROSTER_NONE || from == ROSTER_NONE || to == ROSTER_NONE) return ROSTER_INVALID;
    size_t i = find(r, staff);
    if (i == r->count || r->members[i].staff != staff) return ROSTER_NOT_FOUND;
    if (r->members[i].club != from) return ROSTER_WRONG_CLUB;
    r->members[i].club = to;
    return ROSTER_OK;
}

static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t get32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

RosterResult roster_encode(const Roster *r, uint8_t *out, size_t room, size_t *needed)
{
    if (r->count > UINT32_MAX || r->count > (SIZE_MAX - 12) / 8) return ROSTER_INVALID;
    size_t size = 12 + 8 * r->count;
    if (needed) *needed = size;
    if (!out) return ROSTER_OK;
    if (room < size) return ROSTER_BUFFER_SMALL;
    memcpy(out, magic, sizeof magic);
    put32(out + 8, (uint32_t)r->count);
    for (size_t i = 0; i < r->count; i++) {
        put32(out + 12 + 8 * i, r->members[i].staff);
        put32(out + 16 + 8 * i, r->members[i].club);
    }
    return ROSTER_OK;
}

RosterResult roster_decode(Roster *r, const uint8_t *data, size_t size)
{
    if (!data || size < 12 || memcmp(data, magic, sizeof magic)) return ROSTER_INVALID;
    uint32_t count = get32(data + 8);
    if ((size - 12) % 8 || (size - 12) / 8 != count) return ROSTER_INVALID;
    /* Check all records before allocating or changing the destination. */
    for (size_t i = 0; i < count; i++) {
        uint32_t staff = get32(data + 12 + 8 * i), club = get32(data + 16 + 8 * i);
        if (staff == ROSTER_NONE || club == ROSTER_NONE ||
            (i && staff <= get32(data + 12 + 8 * (i - 1)))) return ROSTER_INVALID;
    }
    size_t bytes = (size_t)count * sizeof(RosterMember);
    if (count && bytes / count != sizeof(RosterMember)) return ROSTER_INVALID;
    RosterMember *members = count ? malloc(bytes) : NULL;
    if (count && !members) return ROSTER_NO_MEMORY;
    for (size_t i = 0; i < count; i++) {
        members[i].staff = get32(data + 12 + 8 * i);
        members[i].club = get32(data + 16 + 8 * i);
    }
    free(r->members);
    r->members = members;
    r->count = r->capacity = count;
    return ROSTER_OK;
}
