/* Retain each country's established nation record, including original Gold
 * spellings and FIFA codes. Only absent associations need a new nation row. */
static int catalog_nation(Db *db, const SeasonDomesticLeague *league, int template)
{
    int nation = find_by_name(db, T_NATION, 4, 51, league->nation);
    if (nation >= 0) return nation;
    nation = domestic_nation_by_code(db, league->code, -1);
    if (nation >= 0) return nation;
    if (strcmp(league->code, league->legacy_code)) {
        int continent = gets32(extra_row(db, T_NATION, template) + 113);
        nation = domestic_nation_by_code(db, league->legacy_code, continent);
        if (nation >= 0) return nation;
    }
    int first_new = next_id(db, T_NATION);
    nation = domestic_nation(db, league->nation, league->code, template);
    if (nation == first_new)
        put16(extra_row(db, T_NATION, nation) + 142, 500);
    return nation;
}

static void catalog_add_roster(Db *db, const SeasonDomesticLeague *league, int nation, int division)
{
    enum { MIN_CLUBS = 4, MAX_CLUBS = 12 };
    int clubs[MAX_CLUBS], reputations[MAX_CLUBS], size = 0;
    int curated = league->clubs[0] && league->clubs[3];
    for (int i = 0; i < next_id(db, T_CLUB); i++) {
        uint8_t *club = extra_row(db, T_CLUB, i);
        if (gets32(club + 83) != nation) continue;
        if (gets32(club + 87) == division) {
            put32(club + 87, UINT32_MAX);
            touch(db, T_CLUB);
        }
        if (curated || !club[4]) continue;
        int reputation = get16(club + 128), at = size;
        while (at > 0 && reputation > reputations[at - 1]) at--;
        if (at >= MAX_CLUBS) continue;
        if (size < MAX_CLUBS) size++;
        memmove(clubs + at + 1, clubs + at, (size_t)(size - at - 1) * sizeof *clubs);
        memmove(reputations + at + 1, reputations + at,
                (size_t)(size - at - 1) * sizeof *reputations);
        clubs[at] = i;
        reputations[at] = reputation;
    }
    for (int i = 0; i < size; i++)
        domestic_assign_club(db, clubs[i], division);

    for (size_t i = 0; i < sizeof league->clubs / sizeof *league->clubs && league->clubs[i]; i++) {
        if (!curated && size >= MIN_CLUBS) break;
        int club = domestic_file_club(db, league->clubs[i], nation, division);
        int already_selected = 0;
        for (int j = 0; j < size; j++) already_selected |= clubs[j] == club;
        if (!already_selected) clubs[size++] = club;
    }
    /* Small or custom databases can omit every domestic club. */
    static const char *const suffix[] = {"United", "Athletic", "Sporting", "City"};
    for (int i = 0; i < MIN_CLUBS && size < MIN_CLUBS; i++) {
        char name[51];
        snprintf(name, sizeof name, "%.32s %s", league->nation, suffix[i]);
        int club = domestic_file_club(db, name, nation, division);
        int already_selected = 0;
        for (int j = 0; j < size; j++) already_selected |= clubs[j] == club;
        if (!already_selected) clubs[size++] = club;
    }
}

static int catalog_records_add(Db *db, const char *region, const char *template_name,
                               const char *template_code,
                               const SeasonDomesticLeague *catalog, size_t count)
{
    int original_clubs = next_id(db, T_CLUB), original_nations = next_id(db, T_NATION);
    int template = find_by_name(db, T_NATION, 4, 51, template_name);
    if (template < 0) template = domestic_nation_by_code(db, template_code, -1);
    if (template < 0 || next_id(db, T_NAT_CLUB) != 2 * original_nations ||
        db->e[T_NATION_COMP].table < 0)
        return 0;
    for (int i = 0; i < 2 * original_nations; i++) {
        const uint8_t *side = extra_row(db, T_NAT_CLUB, i);
        if (gets32(side) != original_clubs + i || gets32(side + 83) != i % original_nations)
            return 0;
    }

    for (size_t i = 0; i < count; i++) {
        const SeasonDomesticLeague *league = &catalog[i];
        int nation = catalog_nation(db, league, template);
        int division = domestic_competition(db, league->name, league->name, nation);
        catalog_add_roster(db, league, nation, division);
    }
    domestic_national_sides(db, original_clubs, original_nations, template);
    fprintf(stderr, "recomp: %s: %zu leagues, %d added nations, %d added clubs\n",
            region, count, next_id(db, T_NATION) - original_nations, next_id(db, T_CLUB) - original_clubs);
    return next_id(db, T_CLUB) - original_clubs;
}


static int continental_records_add(Db *db)
{
    unsigned updates = season_installed_updates();
    int added = 0;
    for (unsigned i = 0; i < SEASON_DOMESTIC_CATALOG_COUNT; i++) {
        SeasonDomesticCatalog catalog = season_domestic_catalog(i);
        if (updates & catalog.update)
            added += catalog_records_add(db, catalog.region, catalog.template_nation, catalog.template_code,
                                         catalog.leagues, catalog.count);
    }
    return added;
}
