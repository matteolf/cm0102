#include "ita_second_teams.h"

static void retain_italian_club(uint32_t id)
{
    if (id >= extra_club_keep_size) {
        unsigned size = id + 1;
        uint8_t *keep = realloc(extra_club_keep, size);
        if (!keep) rt_fatal("Italian competitions: no memory for club retention");
        memset(keep + extra_club_keep_size, 0, size - extra_club_keep_size);
        extra_club_keep = keep;
        extra_club_keep_size = size;
    }
    extra_club_keep[id] = 1;
}

static int ita_second_team_records(Db *db, int year)
{
    static const char *const divisions[] = {
        "Italian Serie C1/A", "Italian Serie C1/B", "Italian Serie C2/A", "Italian Serie D"
    };
    int nation = extra_club_nation(db, "Italy");
    if (nation < 0) return 0;
    int first = next_id(db, T_CLUB);
    for (size_t j = 0; j < sizeof ita_second_teams / sizeof *ita_second_teams; j++) {
        const ItaSecondTeam *team = &ita_second_teams[j];
        int parent = -1, side = -1, duplicates = 0;
        for (int i = 0; i < next_id(db, T_CLUB); i++) {
            const uint8_t *club = extra_row(db, T_CLUB, i);
            if (gets32(club + 83) != nation) continue;
            char name[52], short_name[27];
            field(club + 4, 51, name);
            field(club + 56, 26, short_name);
            if (!strcasecmp(name, team->parent) || !strcasecmp(short_name, team->parent_short))
                parent = i;
            if (!strcasecmp(name, team->reserve) || !strcasecmp(name, team->alternate) ||
                !strcasecmp(name, team->name)) {
                duplicates += side >= 0;
                side = i;
            }
        }
        if (parent < 0 || duplicates) continue;
        int dormant = year < team->debut;
        size_t edition = dormant ? 0 : (size_t)(year - team->debut);
        size_t editions = strlen(team->groups);
        char group = team->groups[edition < editions ? edition : editions - 1];
        int comp = find_by_name(db, T_CLUB_COMP, 4, 51, divisions[group - 'A']);
        if (comp < 0) continue;

        const char *division_name = divisions[group - 'A'];
        int division = dormant ? -1 : gets32(row(db, T_CLUB_COMP, comp));
        if (!dormant && group == 'D') {
            const char *group_name = "Italian Serie D Group B";
            int record = find_by_name(db, T_CLUB_COMP, 4, 51, group_name);
            if (record >= 0) {
                division = gets32(row(db, T_CLUB_COMP, record));
                division_name = group_name;
            } else {
                record = find_by_name(db, T_NATION_COMP, 4, 51, group_name);
                if (record >= 0) {
                    division = gets32(row(db, T_NATION_COMP, record));
                    division_name = group_name;
                }
            }
        }
        const char *name = dormant ? team->reserve :
            (j == 0 && year < 2022 ? team->alternate : team->name);
        uint8_t *club;
        if (side >= 0) {
            club = extra_row(db, T_CLUB, side);
        } else {
            uint8_t seed[CLUB_SIZE];
            memcpy(seed, extra_row(db, T_CLUB, parent), sizeof seed);
            club = add_row(db, T_CLUB);
            memcpy(club, seed, sizeof seed);
            put32(club, (uint32_t)(next_id(db, T_CLUB) - 1));
            for (int offset = 155; offset < 475; offset += 4) put32(club + offset, UINT32_MAX);
            put32(club + 475, UINT32_MAX);
            for (int offset = 480; offset < 560; offset += 4) put32(club + offset, UINT32_MAX);
            for (int offset = 0x73; offset <= 0x7b; offset += 4) put32(club + offset, 0);
            put16(club + 128, 2000);
            club[479] = club[580] = 0;
        }
        if (dormant) put16(club + 128, 1);
        memset(club + 4, 0, 51);
        memcpy(club + 4, name, strlen(name));
        memset(club + 56, 0, 26);
        memcpy(club + 56, name, strlen(name));
        put32(club + 87, (uint32_t)division);
        put32(club + 91, UINT32_MAX);
        club[95] = 255;
        put32(club + 96, UINT32_MAX);
        touch(db, T_CLUB);
        retain_italian_club((uint32_t)gets32(club));
        if (dormant) continue;
        fprintf(stderr, "recomp: Italian second team %s (%s) assigned to %s for %d\n",
                name, team->parent, division_name, year);
    }
    int added = next_id(db, T_CLUB) - first;
    if (added) extra_shift_national(db, first, next_id(db, T_NAT_CLUB), added);
    return added;
}
