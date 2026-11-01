#include "roster_game.h"

#define STAFF_COUNT 0xae2364u
#define STAFF_TABLE 0xae23bcu
#define CLUB_COUNT 0xae235cu
#define CLUB_TABLE 0xae23b4u
#define NATION_COUNT 0xae2350u
#define STAFF_SIZE 0x6eu
#define CLUB_SIZE 0x245u

static uint32_t read32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static int span(uint64_t size, uint32_t start, uint64_t bytes)
{
    return start && start < size && bytes <= size - start && bytes <= UINT64_C(0x100000000) - start;
}

RosterResult roster_import_game(Roster *out, const uint8_t *m, uint64_t size)
{
    if (!m || !span(size, STAFF_TABLE, 4)) return ROSTER_INVALID;
    uint32_t ns = read32(m + STAFF_COUNT), st = read32(m + STAFF_TABLE);
    uint32_t nc = read32(m + CLUB_COUNT), cl = read32(m + CLUB_TABLE);
    uint32_t nn = read32(m + NATION_COUNT);
    if ((uint64_t)nn * 2 > nc ||
        (ns && !span(size, st, (uint64_t)ns * STAFF_SIZE)) ||
        (nc && !span(size, cl, (uint64_t)nc * CLUB_SIZE))) return ROSTER_INVALID;
    uint32_t playing_clubs = nc - 2 * nn;
    Roster next = {0};
    RosterResult result = ROSTER_OK;
    for (uint32_t i = 0; i < ns; i++) {
        const uint8_t *s = m + st + (uint64_t)i * STAFF_SIZE;
        uint32_t club = read32(s + 0x39);
        unsigned job = s[0x3d];
        /* Only active players. A player's parent club is in his contract, not
         * necessarily this link (see loan_release.c). Never import +0x24. */
        if (!club || !read32(s + 0x61) || (job != 11 && job != 12 && job != 13 && job != 15)) continue;
        if (club < cl || (club - cl) % CLUB_SIZE) { result = ROSTER_INVALID; break; }
        uint32_t club_id = (club - cl) / CLUB_SIZE;
        if (club_id >= nc || read32(s) != i || read32(m + club) != club_id) {
            result = ROSTER_INVALID;
            break;
        }
        if (club_id >= playing_clubs) continue; /* national-team records are not playing clubs */
        result = roster_add(&next, club_id, i);
        if (result != ROSTER_OK) break;
    }
    if (result == ROSTER_OK) {
        roster_destroy(out);
        *out = next;
    } else roster_destroy(&next);
    return result;
}
