/* Add domestic data to the chosen world before the native ID pass. The
 * installed database and the contents of existing saves stay untouched. */
enum { T_NATION_COMP = 16 };

static void domestic_file_name(uint8_t *field, size_t width, const char *name)
{
    memset(field, 0, width);
    memcpy(field, name, strnlen(name, width - 1));
}

/* The native player generator retries until it finds names for the new
 * club's nation. Give synthetic players a regional fallback name pool. */
static void domestic_name_pool(Db *db, int nation, int template)
{
    const int tables[] = {T_FIRST, T_SECOND};
    for (size_t t = 0; t < sizeof tables / sizeof *tables; t++) {
        int table = tables[t], added = 0;
        for (int i = 0; i < count(db, table) && added < 32; i++) {
            uint8_t *source = row(db, table, i);
            if (gets32(source + 55) != template || !*source) continue;
            int id = next_id(db, table);
            uint8_t *name = add_row(db, table);
            memcpy(name, source, 60);
            put32(name + 51, (unsigned)id);
            put32(name + 55, (unsigned)nation);
            if (!name[59]) name[59] = 1;
            added++;
        }
    }
}

static int domestic_nation_by_code(Db *db, const char *code, int continent)
{
    int match = -1;
    for (int i = 0; i < next_id(db, T_NATION); i++) {
        const uint8_t *record = extra_row(db, T_NATION, i);
        if (continent >= 0 && gets32(record + 113) != continent) continue;
        if (strncasecmp((const char *)record + 83, code, 4)) continue;
        if (match >= 0) return -1;
        match = i;
    }
    return match;
}

static int domestic_nation(Db *db, const char *name, const char *code, int template)
{
    for (int i = 0; i < next_id(db, T_NATION); i++) {
        uint8_t *row = extra_row(db, T_NATION, i);
        if (!strcasecmp((char *)row + 4, name)) return i;
    }
    int match = domestic_nation_by_code(db, code, -1);
    if (match >= 0) return match;
    uint8_t copy[0x122];
    memcpy(copy, extra_row(db, T_NATION, template), sizeof copy);
    int id = next_id(db, T_NATION);
    uint8_t *r = add_row(db, T_NATION);
    memcpy(r, copy, sizeof copy);
    put32(r, (unsigned)id);
    domestic_file_name(r + 4, 51, name);
    domestic_file_name(r + 56, 26, name);
    domestic_file_name(r + 83, 4, code);
    domestic_file_name(r + 87, 26, name);
    const int refs[] = {122, 128, 272, 276, 280};
    for (size_t i = 0; i < sizeof refs / sizeof *refs; i++) put32(r + refs[i], UINT32_MAX);
    r[284] = 0;
    domestic_name_pool(db, id, template);
    return id;
}

static int domestic_competition(Db *db, const char *name, const char *short_name, int nation)
{
    const int tables[] = {T_CLUB_COMP, T_NATION_COMP};
    for (size_t t = 0; t < sizeof tables / sizeof *tables; t++)
        for (int i = 0; i < next_id(db, tables[t]); i++) {
            uint8_t *c = extra_row(db, tables[t], i);
            if (gets32(c + 93) == nation && !strcmp((char *)c + 4, name)) return gets32(c);
        }

    int id = next_id(db, T_CLUB_COMP) + next_id(db, T_NATION_COMP);
    uint8_t *c = add_row(db, T_NATION_COMP);
    put32(c, (unsigned)id);
    domestic_file_name(c + 4, 52, name);
    domestic_file_name(c + 56, 27, short_name);
    put32(c + 89, get32(extra_row(db, T_NATION, nation) + 113));
    put32(c + 93, (unsigned)nation);
    put32(c + 97, (uint32_t)-2);
    put32(c + 101, (uint32_t)-2);
    put16(c + 105, 1);
    return id;
}

static int domestic_club_matches(const uint8_t *club, const char *names)
{
    const char *actual = (const char *)club + 4;
    size_t size = strnlen(actual, 51);
    for (const char *name = names; name; ) {
        const char *sep = strchr(name, '|');
        size_t len = sep ? (size_t)(sep - name) : strlen(name);
        if (size == len && !strncasecmp(actual, name, len)) return 1;
        name = sep ? sep + 1 : NULL;
    }
    return 0;
}

static void domestic_assign_club(Db *db, int club_id, int division)
{
    put32(extra_row(db, T_CLUB, club_id) + 87, (unsigned)division);
    touch(db, T_CLUB);
    /* Keep historical records through the native trim as league members. */
    if (extra_club_keep && (unsigned)club_id < extra_club_keep_size && extra_club_keep[club_id])
        extra_club_keep[club_id] = 1;
}

static int domestic_file_club(Db *db, const char *names, int nation, int division)
{
    int total = next_id(db, T_CLUB), template = -1;
    for (int i = 0; i < total; i++) {
        uint8_t *club = extra_row(db, T_CLUB, i);
        if (gets32(club + 83) != nation) continue;
        if (template < 0) template = i;
        if (!domestic_club_matches(club, names)) continue;
        domestic_assign_club(db, i, division);
        return i;
    }

    uint8_t copy[CLUB_SIZE];
    memcpy(copy, extra_row(db, T_CLUB, template >= 0 ? template : 0), sizeof copy);
    uint8_t *club = add_row(db, T_CLUB);
    memcpy(club, copy, sizeof copy);
    char name[51];
    snprintf(name, sizeof name, "%.*s", (int)strcspn(names, "|"), names);
    put32(club, (unsigned)total);
    gold_club_title_case((unsigned char *)name, sizeof name);
    domestic_file_name(club + 4, 51, name);
    domestic_file_name(club + 56, 26, name);
    put32(club + 83, (unsigned)nation);
    put32(club + 87, (unsigned)division);
    put32(club + 91, (unsigned)division);
    put32(club + 96, UINT32_MAX);
    if (template < 0) {
        put32(club + 105, UINT32_MAX);
        put32(club + 110, UINT32_MAX);
    }
    club[95] = 255;
    put16(club + 128, 1500);
    for (int offset = 155; offset < 475; offset += 4) put32(club + offset, UINT32_MAX);
    put32(club + 475, UINT32_MAX);
    for (int offset = 480; offset < 560; offset += 4) put32(club + offset, UINT32_MAX);
    club[479] = club[580] = 0;
    return total;
}

static void domestic_national_sides(Db *db, int old_clubs, int old_nations, int template)
{
    int clubs = next_id(db, T_CLUB), nations = next_id(db, T_NATION);
    int added = nations - old_nations;
    /* Move under-21 references first, then the senior block so overlapping
     * old/new ID ranges can never shift the same reference twice. */
    if (added) extra_shift_national(db, old_clubs + old_nations, old_nations, clubs - old_clubs + added);
    extra_shift_national(db, old_clubs, added ? old_nations : 2 * old_nations, clubs - old_clubs);
    if (!added) return;

    uint8_t senior[CLUB_SIZE], junior[CLUB_SIZE];
    memcpy(senior, extra_row(db, T_NAT_CLUB, template), sizeof senior);
    memcpy(junior, extra_row(db, T_NAT_CLUB, old_nations + template), sizeof junior);
    for (int i = 0; i < 2 * added; i++) add_row(db, T_NAT_CLUB);
    for (int i = old_nations - 1; i >= 0; i--)
        memcpy(extra_row(db, T_NAT_CLUB, nations + i),
               extra_row(db, T_NAT_CLUB, old_nations + i), CLUB_SIZE);
    for (int block = 0; block < 2; block++)
        for (int i = old_nations; i < nations; i++) {
            int slot = block * nations + i;
            uint8_t *r = extra_row(db, T_NAT_CLUB, slot);
            memcpy(r, block ? junior : senior, CLUB_SIZE);
            const char *name = (const char *)extra_row(db, T_NATION, i) + 4;
            put32(r, (unsigned)(clubs + slot));
            put32(r + 83, (unsigned)i);
            domestic_file_name(r + 4, 51, name);
            domestic_file_name(r + 56, 26, name);
            put32(r + 105, UINT32_MAX);
            put32(r + 110, UINT32_MAX);
            for (int offset = 155; offset < 475; offset += 4) put32(r + offset, UINT32_MAX);
            put32(r + 475, UINT32_MAX);
            for (int offset = 480; offset < 560; offset += 4) put32(r + offset, UINT32_MAX);
        }
}

static int oceania_records_add(Db *db, unsigned year)
{
    if (!(season_installed_updates() & SEASON_UPDATE_OCEANIA)) return 0;
    int old_clubs = next_id(db, T_CLUB), old_nations = next_id(db, T_NATION);
    int template = find_by_name(db, T_NATION, 4, 51, "American Samoa");
    if (template < 0) template = domestic_nation_by_code(db, "ASA", -1);
    if (template < 0) template = domestic_nation_by_code(db, "ASM", -1);
    if (template < 0 || next_id(db, T_NAT_CLUB) != 2 * old_nations ||
        db->e[T_NATION_COMP].table < 0) {
        fprintf(stderr, "recomp: Oceania: unsupported source database layout\n");
        return -1;
    }
    for (int i = 0; i < 2 * old_nations; i++) {
        uint8_t *side = extra_row(db, T_NAT_CLUB, i);
        if (gets32(side) != old_clubs + i || gets32(side + 83) != i % old_nations) {
            fprintf(stderr, "recomp: Oceania: unsupported national-club ordering\n");
            return -1;
        }
    }

    size_t count, leagues = 0;
    const SeasonOceaniaLeague *catalog = season_oceania_leagues(&count);
    for (size_t i = 0; i < count; i++) {
        const SeasonOceaniaLeague *league = &catalog[i];
        if (!season_oceania_uses_edition(league, year)) continue;

        int nation = find_by_name(db, T_NATION, 4, 51, league->nation);
        if (nation < 0) nation = domestic_nation_by_code(db, season_oceania_alternate_code(league->code), -1);
        if (nation < 0) nation = domestic_nation(db, league->nation, league->code, template);
        int division = domestic_competition(db, league->name, league->short_name, nation);
        for (int j = 0; j < next_id(db, T_CLUB); j++) {
            uint8_t *club = extra_row(db, T_CLUB, j);
            if (gets32(club + 87) == division) {
                put32(club + 87, UINT32_MAX);
                touch(db, T_CLUB);
            }
        }
        for (size_t j = 0; j < SEASON_DOMESTIC_MAX_CLUBS && league->clubs[j]; j++)
            domestic_file_club(db, league->clubs[j], nation, division);
        leagues++;
    }
    domestic_national_sides(db, old_clubs, old_nations, template);
    fprintf(stderr, "recomp: Oceania: %zu leagues for %u, %d added nations, %d added clubs\n",
            leagues, year, next_id(db, T_NATION) - old_nations, next_id(db, T_CLUB) - old_clubs);
    return next_id(db, T_CLUB) - old_clubs;
}
