/* Test of the names lookup after the table (0.6.2 open item 71, src/recomp_rt/win/season_names.c).
 *
 * Usage: season_names_test <names.tsv of the build> <scratch folder>
 * After the table's last season each file keeps the names of its last season with a name (the after-table rule), and
 * up to the last season nothing changes. A small table of the test checks a file named in the last season, a file
 * whose names end earlier, a gap inside the table, a second load and a load that fails. The names table of the
 * build checks every file and object to 2301. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_comps.h"
#include "season_names.h"
#include "season_rules.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The game side, which the lookup never calls. */
Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;
static int game_year, game_month, game_day;
enum { DB_RECORD = 0x10400, DB_RECORD_SIZE = 107 };
void o_008386f0(void) {}
const SeasonCompClass season_comp_classes[] = {{0x20000, "eng_prm", "EngPrm", SEASON_KIND_LEAGUE}};
const int season_comp_class_count = 1;
int season_code_on(void) { return 1; }
int season_changing_rules(void) { return 1; }
int season_start_year(void) { return 2025; }
int season_change_point(void) { return 0; }
int season_change_renames(void) { return 0; }
uint32_t rt_league_entry_count(void) { return 0; }
void season_change_rename(uint32_t rec, const char *name) { snprintf(win_str(rec + 4), 52, "%s", name); }
const char *season_change_data_name(uint32_t rec)
{
    if (rec == DB_RECORD) return "Swiss National Division A";
    if (rec == DB_RECORD + DB_RECORD_SIZE) return "Singaporean League";
    if (rec == DB_RECORD + 2 * DB_RECORD_SIZE) return "Indian National Football League";
    return NULL;
}
const char *season_comps_file(uint32_t obj) { (void)obj; return NULL; }
uint32_t season_comps_record(const char *name) { (void)name; return 0; }
void season_comps_before_comp_table(void) {}
int win_game_date(int *year, int *month, int *day)
{
    *year = game_year;
    *month = game_month;
    *day = game_day;
    return game_year != 0;
}

static int failures;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
    fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

static void write_file(const char *path, const char *text)
{
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(2); }
    fputs(text, f);
    fclose(f);
}

static int is(const char *got, const char *want)
{
    return want ? got && !strcmp(got, want) : !got;
}

#define NAME(file, season, n) season_names_get_nth(file, season, n, NULL)

int main(int argc, char **argv)
{
    if (argc != 3) {
        fprintf(stderr, "usage: season_names_test <names.tsv> <scratch folder>\n");
        return 2;
    }
    char path[1024];
    snprintf(path, sizeof path, "%s/names-small.tsv", argv[2]);
    write_file(path, "#bosman-names\t2\t6\nseason\tfile\tn\tlong\tshort\tabbr\n"
                     "2025\tlast\t0\tLast 2025\tL25\tL\n2027\tlast\t0\tLast 2027\tL27\tL\n"
                     "2025\tearly\t0\tEarly 0\tE0\tE\n2025\tearly\t1\tEarly 1\tE1\tE\n"
                     "2024\tgap\t0\tGap 2024\tG24\tG\n2026\tgap\t0\tGap 2026\tG26\tG\n");
    CHECK(season_names_load(path) == 6, "the small table");
    CHECK(is(NAME("last", 2027, 0), "Last 2027") && is(NAME("last", 2028, 0), "Last 2027") &&
          is(NAME("last", 2301, 0), "Last 2027"), "a file named in the last season keeps its names");
    CHECK(is(NAME("early", 2026, 0), NULL) && is(NAME("early", 2027, 1), NULL), "inside the table nothing changes");
    CHECK(is(NAME("early", 2028, 0), "Early 0") && is(NAME("early", 2301, 1), "Early 1") &&
          is(NAME("early", 2301, 2), "Early 1"), "a file whose names end earlier keeps its last names");
    CHECK(is(NAME("gap", 2025, 0), NULL) && is(NAME("gap", 2300, 0), "Gap 2026"), "a gap inside the table stays");
    CHECK(is(NAME("none", 2300, 0), NULL), "a file with no row");
    snprintf(path, sizeof path, "%s/names-bad.tsv", argv[2]);
    write_file(path, "#bosman-names\t2\t2\nseason\tfile\tn\tlong\tshort\tabbr\n2027\tlast\t0\tLast\tL\tL\n2027\tbad\n");
    CHECK(season_names_load(path) == 0 && is(NAME("last", 2300, 0), NULL), "a load that fails keeps no name");

    /* The names table of the build: after the table every file and object gives the names of the file's last
     * season with a name, to 2301. */
    int n = season_names_load(argv[1]), files = 0, wrong = 0;
    CHECK(n > 1000, "the names table of the build: %d rows", n);
    CHECK(is(NAME("eng_prm", 1900, 0), "Football League First Division") &&
          is(NAME("eng_prm", 1991, 0), "Football League First Division") &&
          is(NAME("eng_prm", 1992, 0), "FA Premier League") &&
          is(NAME("eng_first", 1991, 0), "Football League Second Division") &&
          is(NAME("eng_first", 1992, 0), "Football League First Division") &&
          is(NAME("eng_third", 1991, 0), "Football League Fourth Division"),
          "the historical English levels use their names on both sides of 1992/93");
    CHECK(is(NAME("european_cup", 1954, 0), NULL) &&
          is(NAME("european_cup", 1991, 0), "European Champion Clubs\x92" " Cup") &&
          is(NAME("european_cup", 1992, 0), "UEFA Champions League") &&
          is(NAME("uefa_cup", 1970, 0), NULL) &&
          is(NAME("uefa_cup", 1971, 0), "UEFA Cup"),
          "historical European cup names are bounded by their sourced seasons");
    CHECK(is(NAME("conmebol_liber", 1963, 0), "Copa de Campeones de Am\xe9rica") &&
          is(NAME("conmebol_liber", 1964, 0), "Copa Libertadores"),
          "the 1965 Libertadores edition takes its new name in season 1964/65");
    CHECK(is(NAME("euro_champ", 1966, 0), "European Nations\x92" " Cup") &&
          is(NAME("euro_champ", 1967, 0), "UEFA European Championship") &&
          is(NAME("goldcup", 1974, 0), "Campeonato Sudamericano de Selecciones") &&
          is(NAME("goldcup", 1975, 0), "Copa Am\xe9rica"),
          "the European and South American championships follow their historical editions");
    CHECK(is(NAME("spa_cup", 1935, 0), "Copa del Presidente de la Rep\xfa" "blica") &&
          is(NAME("spa_cup", 1936, 0), NULL) &&
          is(NAME("spa_cup", 1938, 0), "Torneo Nacional de F\xfatbol") &&
          is(NAME("spa_cup", 1975, 0), "Copa del General\xedsimo") &&
          is(NAME("spa_cup", 1976, 0), "Copa del Rey"),
          "the Spanish cup uses the documented editions and retains the wartime gap");
    g_mem = calloc(1, 0xae23d4);
    if (!g_mem) return 2;
    const uint32_t object = 0x10000, record = 0x10100, table = 0x10200;
    wr32(g_mem, 0xadadf8, 1);
    wr32(g_mem, 0xadadfc, table);
    wr32(g_mem, table, object);
    wr32(g_mem, object, 0x20000);
    wr32(g_mem, object + 4, record);
    CHECK(season_names_apply(1991) == 1 &&
          is(win_str(record + 4), "Football League First Division") &&
          is(win_str(record + 56), "First Division"),
          "the historical starting season writes both names to the game record");
    char old[52];
    CHECK(season_names_rename_object(object, 1992, old, sizeof old) == 1 &&
          is(old, "Football League First Division") &&
          is(win_str(record + 4), "FA Premier League") &&
          season_names_rename_object(object, 1993, old, sizeof old) == 0,
          "the season update renames the record once");
    wr32(g_mem, 0xae23d0, DB_RECORD);
    wr32(g_mem, 0xae2378, 3);
    CHECK(season_names_apply_records(2002) == 1 &&
          is(win_str(DB_RECORD + 4), "Nationalliga A") &&
          season_names_apply_records(2003) == 1 &&
          is(win_str(DB_RECORD + 4), "Swiss Super League"),
          "the Swiss name changes on its uninstantiated record using the original key");
    char *singapore = win_str(DB_RECORD + DB_RECORD_SIZE + 4);
    strcpy(singapore, "S.League");
    game_year = 2018;
    game_month = 3;
    game_day = 30;
    season_names_apply_dates(1);
    CHECK(is(singapore, "S.League"), "the previous name remains the day before the change");
    game_day = 31;
    season_names_apply_dates(1);
    CHECK(is(singapore, "Singapore Premier League"), "the new name is applied on the documented date");
    strcpy(singapore, "Singaporean League");
    game_year = 2025;
    season_names_apply_dates(0);
    CHECK(is(singapore, "Singapore Premier League"), "a later start uses the latest dated name");
    char *india = win_str(DB_RECORD + 2 * DB_RECORD_SIZE + 4);
    game_year = 2026;
    game_month = 2;
    game_day = 26;
    season_names_apply_dates(0);
    CHECK(is(india, "I-League"), "a start before the first IFL match still uses I-League");
    game_day = 27;
    season_names_apply_dates(1);
    CHECK(is(india, "Indian Football League"), "the Indian league takes its new name on opening day");
    free(g_mem);
    g_mem = NULL;
    CHECK(is(NAME("new_conference_league", 2020, 0), NULL) &&
          is(NAME("new_conference_league", 2021, 0), "UEFA Europa Conference League") &&
          is(NAME("new_conference_league", 2023, 0), "UEFA Europa Conference League") &&
          is(NAME("new_conference_league", 2024, 0), "UEFA Conference League") &&
          is(NAME("uefa_cup", 2024, 0), "UEFA Europa League"),
          "the Conference League changes name in 2024/25 on its own record");
    CHECK(is(NAME("con_champ", 2007, 0), "CONCACAF Champions Cup") &&
          is(NAME("con_champ", 2008, 0), "CONCACAF Champions League") &&
          is(NAME("con_champ", 2022, 0), "CONCACAF Champions League") &&
          is(NAME("con_champ", 2023, 0), "CONCACAF Champions Cup"),
          "the CONCACAF changes start with the 2008/09 and 2024 editions");
    CHECK(is(NAME("oceania_nations", 2022, 0), "OFC Nations Cup") &&
          is(NAME("oceania_nations", 2023, 0), "OFC Men's Nations Cup") &&
          is(NAME("oceania_nations", 2024, 0), "OFC Men's Nations Cup"),
          "the OFC name persists between editions");
    const char *levain_short = NULL;
    CHECK(is(NAME("jap_j_cup", 2024, 0), "J.League YBC Levain Cup") &&
          is(NAME("jap_j_cup", 2025, 0), NULL) &&
          is(season_names_get_nth("jap_j_cup", 2026, 0, &levain_short),
             "J.League Yamazaki Biscuit Levain Cup") && is(levain_short, "Levain Cup"),
          "the Japanese League Cup uses the new name from the 2026/27 edition");
    CHECK(is(NAME("fra_third", 2025, 0), "Championnat National") &&
          is(NAME("fra_third", 2026, 0), "Ligue 3") &&
          is(NAME("fra_cfa", 2025, 0), "National 2") &&
          is(NAME("fra_cfa", 2026, 0), "National 1") &&
          is(NAME("fra_lower", 2025, 0), "National 3") &&
          is(NAME("fra_lower", 2026, 0), "National 2"),
          "the three French divisions change together in 2026/27");
    FILE *f = fopen(argv[1], "rb");
    char line[512], seen[1024][64];
    int last[1024], most[1024];
    while (f && fgets(line, sizeof line, f)) {
        int season, k;
        char file[64];
        if (sscanf(line, "%d\t%63[^\t]\t%d", &season, file, &k) != 3) continue;
        int i = 0;
        while (i < files && strcmp(seen[i], file)) i++;
        if (i == files && files < 1024) snprintf(seen[files], 64, "%s", file), last[files] = 0, most[files++] = 0;
        if (i < files && season > last[i]) last[i] = season, most[i] = k;
        else if (i < files && season == last[i] && k > most[i]) most[i] = k;
    }
    if (f) fclose(f);
    for (int i = 0; i < files; i++)
        for (int k = 0; k <= most[i]; k++)
            for (int season = 2028; season <= 2301; season += 91) {
                const char *want = NAME(seen[i], last[i], k), *got = NAME(seen[i], season, k);
                if (!is(got, want) && wrong++ < 5) fprintf(stderr, "  %s %d %d: %s\n", seen[i], k, season, got ? got : "none");
            }
    CHECK(files > 100 && !wrong, "%d files, %d names after the table differ from the last season's", files, wrong);
    printf(failures ? "FAILED: %d\n" : "PASS\n", failures);
    return failures ? 1 : 0;
}
