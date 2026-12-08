/* Prepare records in the data load, then assign clubs after the historical
 * division moves and only if the career has selected Italy. */
typedef struct {
    const char *group;
    const char *club;
    int reserve;
} PyramidRosterRow;
#include "italian_pyramid_roster.inc"

typedef struct {
    const char *group;
    int club;
} PyramidSeed;

static PyramidSeed pyramid_seeds[sizeof italian_pyramid_roster / sizeof *italian_pyramid_roster];
static size_t pyramid_seed_count;

static int pyramid_file_club(Db *db, const char *names, int nation)
{
    char canonical[52], key[208], alias[208] = "";
    size_t length = strcspn(names, "|");
    snprintf(canonical, sizeof canonical, "%.*s", (int)length, names);
    gold_career_fold(key, canonical);
    if (names[length]) gold_career_fold(alias, names + length + 1);

    int match = -1;
    for (int i = 0; i < next_id(db, T_CLUB); i++) {
        const uint8_t *club = extra_row(db, T_CLUB, i);
        if (gets32(club + 83) != nation) continue;
        char full_name[52], short_name[27], full_key[208], short_key[208];
        field(club + 4, 51, full_name);
        field(club + 56, 26, short_name);
        gold_career_fold(full_key, full_name);
        gold_career_fold(short_key, short_name);
        if (strcmp(key, full_key) && strcmp(key, short_key) &&
            (!*alias || (strcmp(alias, full_key) && strcmp(alias, short_key)))) continue;
        if (match >= 0) return -2;
        match = i;
    }
    return match;
}

static int italian_pyramid_records(Db *db, int year)
{
    /* This catalogue is the 2026/27 Italian structure. Do not materialize its
     * competitions or clubs in careers that start before the catalogue exists. */
    if (year < 2026) return 0;
    int nation = extra_club_nation(db, "Italy");
    if (nation < 0 || db->e[T_NATION_COMP].table < 0) return 0;
    int first = next_id(db, T_CLUB);
    const char *group = NULL;
    for (size_t i = 0; i < sizeof italian_pyramid_roster / sizeof *italian_pyramid_roster; i++) {
        PyramidRosterRow roster = italian_pyramid_roster[i];
        if (roster.group) {
            group = roster.group;
            domestic_competition(db, group, group + sizeof "Italian", nation);
            continue;
        }
        int club = pyramid_file_club(db, roster.club, nation);
        if (club == -2) continue;
        if (club < 0) {
            club = domestic_file_club(db, roster.club, nation, -1);
            uint8_t *added = extra_row(db, T_CLUB, club);
            put32(added + 105, UINT32_MAX);
            put32(added + 110, UINT32_MAX);
            for (int offset = 0x73; offset <= 0x7b; offset += 4) put32(added + offset, 0);
            added[100] = 3; /* amateur */
            touch(db, T_CLUB);
        }
        if (roster.reserve && gets32(extra_row(db, T_CLUB, club) + 87) < 0) {
            char canonical[52];
            snprintf(canonical, sizeof canonical, "%.*s", (int)strcspn(roster.club, "|"), roster.club);
            domestic_file_name(extra_row(db, T_CLUB, club) + 4, 51, canonical);
            touch(db, T_CLUB);
        }
        uint8_t *record = extra_row(db, T_CLUB, club);
        int renamed = gold_club_title_case(record + 4, 51);
        renamed |= gold_club_title_case(record + 56, 26);
        if (renamed) touch(db, T_CLUB);
        pyramid_seeds[pyramid_seed_count++] = (PyramidSeed){group, club};
    }
    int added = next_id(db, T_CLUB) - first;
    if (added) extra_shift_national(db, first, next_id(db, T_NAT_CLUB), added);
    return added;
}

void season_records_seed_pyramid(void)
{
    uint32_t nation = rd32(g_mem, season_league_entry_address(SEASON_LEAGUE_ENTRY_ITALY));
    if (!nation || !(g_mem[nation + 0x11cu] & 2u)) return;
    uint32_t table = rd32(g_mem, 0xae23b4u), total = rd32(g_mem, 0xae235cu);
    if (!table) return;

    const char *group = NULL;
    uint32_t target = 0;
    size_t assigned = 0;
    for (size_t i = 0; i < pyramid_seed_count; i++) {
        PyramidSeed seed = pyramid_seeds[i];
        if (seed.group != group) {
            group = seed.group;
            target = season_comps_record(group);
        }
        if (!target || rd32(g_mem, target + 0x5du) != nation || (uint32_t)seed.club >= total) continue;
        uint32_t club = table + (uint32_t)seed.club * CLUB_SIZE;
        if (rd32(g_mem, club + 0x53u) != nation) continue;
        const char *current = season_change_data_name(rd32(g_mem, club + 0x57u));
        if (current && strcmp(current, "Italian Serie D") && strcmp(current, "A Lower Division")) continue;
        wr32(g_mem, club + 0x57u, target);
        assigned++;
    }
    if (assigned) fprintf(stderr, "recomp: Italy: seeded %zu clubs in the domestic pyramid\n", assigned);
}

/* Older careers stored the federation's display spelling in both club
 * fields. Match the exact catalogue label before updating an existing club. */
void season_records_normalize_saved_pyramid_names(void)
{
    uint32_t clubs = rd32(g_mem, 0xae23b4u), total = rd32(g_mem, 0xae235cu);
    uint32_t nations = rd32(g_mem, 0xae23a8u), nation_count = rd32(g_mem, 0xae2350u);
    if (!clubs || !nations || nation_count > total / 2 || total > (UINT32_MAX - clubs) / CLUB_SIZE)
        return;

    for (uint32_t i = 0; i < total - 2 * nation_count; i++) {
        uint8_t *club = g_mem + clubs + i * CLUB_SIZE;
        uint32_t nation = gets32(club + 83);
        if (nation < nations || (nation - nations) % 290u ||
            (nation - nations) / 290u >= nation_count || memcmp(g_mem + nation + 83, "ITA", 3))
            continue;

        char original[52];
        field(club + 4, 51, original);
        unsigned char display[52];
        size_t original_length = strlen(original);
        memcpy(display, original, original_length + 1);
        if (!gold_club_title_case(display, sizeof display)) continue;

        for (size_t j = 0; j < sizeof italian_pyramid_roster / sizeof *italian_pyramid_roster; j++) {
            const char *names = italian_pyramid_roster[j].club;
            if (!names) continue;
            size_t length = strcspn(names, "|");
            if (length != original_length || memcmp(original, names, length)) continue;
            memcpy(club + 4, display, length);
            gold_club_title_case(club + 56, 26);
            break;
        }
    }
}
