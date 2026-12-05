/* The whole season part of a save (season_change.c): the write puts exactly the bytes that the size gives, and
 * a part read back writes the same bytes. The save (season.c add_part) allocates PART_SIZE + the size with
 * malloc and the write fills it, so a write past the size overruns that heap block. In 0.6.0 the empty row A18
 * list at the end of the part stored a count of 4 bytes that the size left out (0.6.1 items 4 and 10). On glibc
 * (Linux) that overrun hits the header of the next chunk when the block has no slack: a request of 16 * k + 5 to
 * 16 * k + 8 bytes. free() then stops the program ("double free or corruption"), after the original save wrote
 * the file and before the part went in, and the load of that save stops at the box "index.cpp 5809". A 2001/02
 * game first has news and renames in its part at the 2002 season change, so its saves from about June 2002
 * crashed on Linux. The test runs parts with 0 to 15 bytes of news text, so the block size takes every value
 * mod 16. ctest season_part. */
#include "win.h"
#include "season_rules.h"
#include "season_change.h"
#include "caps_wide.h"
#include "training_assignments.h"
#include "club_teams.h"
#include "youth_tactics.h"
#include "youth_leagues.h"
#include "intake_ledger.h"
#include "regen_origin.h"
#include "hidden_search.h"
#include "role_editor.h"
#include "attribute_trends.h"
#include "player_market.h"
#include "academy_state.h"
const uint32_t rt_site_main_poll=0x12345678;
int tier_a_in_play(void){return 0;}
uint64_t host_unix_time_us(void){return 0;}
void o_008423f0(void){}
void o_00843e10(void){}
void historical_intake_reset(void){}
void historical_intake_day(void){}
void historical_intake_clubs_changed(void){}
void academy_day(void){}
uint32_t rt_league_entry_count(void){return 35;}
int youth_leagues_sync(void){return 0;}
void youth_matches_day(void){}
void youth_runtime_reset(void) {}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* The game side that the part functions never call. */
int options_bool(int id){(void)id;return 1;}
Cpu cpu;Fpu fpu;
void rt_attribute_audit(const char *stage){(void)stage;}
uint8_t *g_mem;
int rt_unwinding;
void rt_fatal(const char *format,...){(void)format;abort();}
uint32_t rt_callback(uint32_t target, int nargs, const uint32_t *args) { (void)target, (void)nargs, (void)args; return target==0x5431e0?10:0; }
uint32_t win_static_alloc(uint32_t size) { (void)size; return 0x200000; }
void o_005cc510(void) {}
void o_005d5ae0(void) {}
static char matched_name[64];
void o_0060efd0(void) {snprintf(matched_name,sizeof matched_name,"%s",win_str(rt_arg(0)));rt_ret_cdecl(0);}
void o_0077bc80(void) {}
void o_00782b70(void) {}
void o_00784100(void) {}
void o_00784eb0(void) {}
static int selected_start_year=2001;
int season_start_year(void) { return selected_start_year; }
int season_game_changes(void) { return 1; }
int season_changing_rules(void) { return 1; }
int season_code_on(void) { return 1; }
int season_game_on(void) { return 0; }
int season_day_of_year(int y, int m, int d) { (void)y, (void)m; return d; }
void season_from_day_of_year(int y, int doy, int *m, int *d) { (void)y; *m = 1, *d = doy; }
int season_fifa_day(int y, int m, int want) { (void)y, (void)m; return want; }
int season_intl_finals_busy(int conf, int y, int doy) { (void)conf, (void)y, (void)doy; return 0; }
int season_gold_cup_busy(int y, int doy) { (void)y, (void)doy; return 0; }
const SeasonCompClass season_comp_classes[1];
const int season_comp_class_count = 0;
const SeasonCompClass *season_comps_class(uint32_t vtable) { (void)vtable; return NULL; }
const char *season_comps_file(uint32_t obj) { (void)obj; return NULL; }
const char *season_comps_file_of(uint32_t obj) { (void)obj; return NULL; }
void season_comps_reset(void) {}
void season_comps_pyramid_new_game(int year) { (void)year; }
void season_names_apply_dates(int due_only) { (void)due_only; }
void season_cup_groups_reset(void) {}
void season_intl_qual_reset(void) {}
void season_uefa_league_reset(void) {}
void season_playoffs_hold(void) {}
void season_playoffs_release(void) {}
const SeasonRuleKind season_kind_club_cups, season_kind_club_world, season_kind_comps, season_kind_cup_breaks,
    season_kind_cups, season_kind_divisions, season_kind_intl, season_kind_ita_serie_c, season_kind_names,
    season_kind_new_cups, season_kind_playoffs, season_kind_sizes, season_kind_subs,
    season_kind_uefa;

static int initialized_year, initialized_count;
static void record_new_game(int year){initialized_year=year;initialized_count++;}
const SeasonRuleKind season_kind_nation={"nation",record_new_game,NULL,NULL,NULL,NULL,NULL};

uint32_t season_change_part_size(void);
void season_change_part_write(uint8_t *out);
void season_change_reset(void);

#define NAME_ROOM 51u
#define ROOM 1024u
#define MARK 0xa5

static int failures;

static void check(int ok, const char *text)
{
    printf("%s  %s\n", ok ? "ok  " : "FAIL", text);
    if (!ok) failures++;
}

static uint32_t put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); return 4; }

/* A part as a save of a 2001/02 game after the 2002 change holds it: one news field of 2002 with len bytes of
 * text, two renames (the French first and second division), the season point 2002 and an empty row A18 list,
 * which has no bytes. */
static uint32_t make_part(uint8_t *p, uint32_t len)
{
    uint32_t at = put32(p, 1);
    at += put32(p + at, 2002);
    at += put32(p + at, 0);
    at += put32(p + at, len);
    for (uint32_t i = 0; i < len; i++) p[at++] = (uint8_t)('a' + i);
    at += put32(p + at, 2);
    const char *names[2] = {"Division 1", "Division 2"};
    for (uint32_t r = 0; r < 2; r++) {
        at += put32(p + at, 40 + r);
        memset(p + at, 0, NAME_ROOM);
        memcpy(p + at, names[r], strlen(names[r]));
        at += NAME_ROOM;
    }
    at += put32(p + at, 2002);
    return at;
}

/* 0.6.2 slice 12 (fault 30): caps above 255 stay in the byte as 255 and in the store, and the season part of version
 * 3 keeps them. */
static void caps_test(void)
{
    char text[200];
    caps_wide_reset();
    uint32_t b = 253;
    b = caps_wide_add(7, b);
    check(b == 254 && caps_wide_full(7, b) == 254 && !caps_wide_count(), "caps 253 + 1: byte 254, nothing stored");
    b = caps_wide_add(7, b);
    check(b == 255 && caps_wide_full(7, b) == 255 && !caps_wide_count(), "caps 254 + 1: byte 255, nothing stored");
    b = caps_wide_add(7, b);
    check(b == 255 && caps_wide_full(7, b) == 256, "caps 255 + 1: byte 255 (not 0, so no second first cap), 256 caps");
    b = caps_wide_add(7, b);
    check(b == 255 && caps_wide_full(7, b) == 257 && caps_wide_count() == 1, "caps 256 + 1: 257 caps, one player");
    check(caps_wide_full(8, 255) == 255 && caps_wide_full(8, 40) == 40, "another player: his byte");
    check(caps_wide_full(7, 12) == 12, "a byte below 255 is the caps, whatever is stored");
    check(caps_wide_add(7, 254) == 255 && caps_wide_full(7, 255) == 255 && !caps_wide_count(),
          "a byte that reaches 255 again (a staff id used again): the old count goes");
    for (int i = 0; i < 300; i++) caps_wide_add(9, 255);
    check(caps_wide_full(9, 255) == 555, "300 caps after 255: 555");

    /* A part of version 2 with no caps writes the same bytes as before: the 0.6.1 layout. */
    {
        uint8_t in[ROOM], out[ROOM];
        caps_wide_reset();
        uint32_t n = make_part(in, 5);
        int read = season_change_part_read(in, n, 2);
        check(read == 1 && season_change_part_form() == 2 && season_change_part_size() == n,
              "a 0.6.1 part (version 2): read, version 2 again, same size");
        if (read) season_change_part_write(out);
        check(!memcmp(in, out, n) && !caps_wide_count(), "a 0.6.1 part: same bytes back, no caps above 255");
    }
    /* Version 3: news, renames, an empty row A18 list (its count 0 now written) and two players. */
    for (int list = 0; list < 2; list++) {
        static uint8_t in[ROOM], out[ROOM], again[ROOM];
        uint32_t at = make_part(in, 3);
        at += put32(in + at, (uint32_t)list);
        for (int e = 0; e < list; e++) {
            memset(in + at, 0, SEASON_FRIENDLY_ENTRY);
            put32(in + at, 99);
            at += SEASON_FRIENDLY_ENTRY;
        }
        uint32_t caps_at = at;
        at += put32(in + at, 2);
        at += put32(in + at, 1234);
        at += put32(in + at, 256);
        at += put32(in + at, 77);
        at += put32(in + at, 301);
        int read = season_change_part_read(in, at, 3);
        snprintf(text, sizeof text, "version 3 with %d row A18 entries: read, caps 256 and 301", list);
        check(read == 1 && caps_wide_full(1234, 255) == 256 && caps_wide_full(77, 255) == 301, text);
        uint32_t size = season_change_part_size();
        memset(out, MARK, sizeof out);
        if (read && size <= ROOM) season_change_part_write(out);
        int past = 0;
        for (uint32_t i = size; i < ROOM; i++)
            if (out[i] != MARK) past++;
        snprintf(text, sizeof text, "version 3 with %d row A18 entries: version 3, size %u of %u, same bytes back, "
                 "%d past", list, size, at, past);
        check(season_change_part_form() == 3 && size == at && !past && !memcmp(in, out, at), text);
        /* A reader of version 2 (the read of 0.6.0 and 0.6.1: the list to its end) takes the news, names and list. */
        caps_wide_reset();
        read = season_change_part_read(in, at, 2);
        snprintf(text, sizeof text, "version 3 with %d row A18 entries, read as version 2: read, the caps left", list);
        check(read == 1 && !caps_wide_count(), text);
        if (read) season_change_part_write(again);
        uint32_t kept = list ? caps_at : caps_at - 4;   /* version 2 writes no count for an empty list */
        check(season_change_part_size() == kept && !memcmp(in, again, kept),
              "  and its news, names and row A18 list are those of the part");
        /* Damaged caps fields. */
        put32(in + caps_at, 3);
        check(season_change_part_read(in, at, 3) == 0 && !caps_wide_count(), "a caps count larger than the part: damaged");
        put32(in + caps_at, 2);
        put32(in + caps_at + 8, 200);
        check(season_change_part_read(in, at, 3) == 0, "a stored count of 255 or less: damaged");
        put32(in + caps_at + 8, 256);
        put32(in + caps_at + 12, 1234);
        check(season_change_part_read(in, at, 3) == 0, "one player twice: damaged");
        put32(in + caps_at + 12, 77);
        put32(in + at, 0xdeadbeefu);
        check(season_change_part_read(in, at + 4, 3) == 0, "bytes after the caps in version 3: damaged");
        put32(in + at, 0);                    /* version 4 and later: an empty goals field after the caps */
        put32(in + at + 4, 0xdeadbeefu);
        check(season_change_part_read(in, at + 8, 5) == 1 && caps_wide_full(77, 255) == 301,
              "  but a later version keeps its own fields after the caps and goals");
    }
    caps_wide_reset();
}

/* 0.6.2 item 66: international goals above 255 stay in the byte as 255 and in the store, and version 4 keeps them
 * after the caps field. */
static void goals_test(void)
{
    char text[200];
    caps_wide_reset();
    uint32_t b = goals_wide_add(5, 250, 3);
    check(b == 253 && goals_wide_full(5, b) == 253 && !goals_wide_count(), "goals 250 + 3: byte 253, nothing stored");
    b = goals_wide_add(5, b, 2);
    check(b == 255 && goals_wide_full(5, b) == 255 && !goals_wide_count(), "goals 253 + 2: byte 255, nothing stored");
    b = goals_wide_add(5, 253, 4);
    check(b == 255 && goals_wide_full(5, b) == 257, "goals 253 + 4: byte 255 (not 1), 257 goals");
    b = goals_wide_add(5, b, 0);
    check(b == 255 && goals_wide_full(5, b) == 257, "goals 257 + 0: 257");
    b = goals_wide_add(5, b, 3);
    check(b == 255 && goals_wide_full(5, b) == 260 && goals_wide_count() == 1, "goals 257 + 3: 260, one player");
    check(caps_wide_full(5, 255) == 255 && !caps_wide_count(), "goals are not caps");
    check(goals_wide_add(5, 100, 1) == 101 && !goals_wide_count(), "a byte below 255 again: the old count goes");

    /* Version 4: the caps field (here empty) and then the goals. */
    static uint8_t in[ROOM], out[ROOM];
    uint32_t at = make_part(in, 2);
    at += put32(in + at, 0);                  /* the row A18 list */
    uint32_t caps_at = at;
    at += put32(in + at, 1);
    at += put32(in + at, 31);
    at += put32(in + at, 280);
    uint32_t goals_at = at;
    at += put32(in + at, 1);
    at += put32(in + at, 31);
    at += put32(in + at, 300);
    int read = season_change_part_read(in, at, 4);
    check(read == 1 && caps_wide_full(31, 255) == 280 && goals_wide_full(31, 255) == 300,
          "version 4: read, 280 caps and 300 goals");
    uint32_t size = season_change_part_size();
    memset(out, MARK, sizeof out);
    if (read && size <= ROOM) season_change_part_write(out);
    snprintf(text, sizeof text, "version 4: version %d, size %u of %u, same bytes back", season_change_part_form(),
             size, at);
    check(season_change_part_form() == 4 && size == at && !memcmp(in, out, at), text);
    put32(in + caps_at, 0);                   /* no caps above 255: the goals alone */
    memmove(in + caps_at + 4, in + goals_at, at - goals_at);
    at -= goals_at - caps_at - 4;
    read = season_change_part_read(in, at, 4);
    check(read == 1 && !caps_wide_count() && goals_wide_full(31, 255) == 300, "version 4 with goals only: read");
    size = season_change_part_size();
    if (read && size <= ROOM) season_change_part_write(out);
    check(season_change_part_form() == 4 && size == at && !memcmp(in, out, at),
          "version 4 with goals only: version 4, same bytes back (the caps count 0 is written)");
    put32(in + at - 4, 255);
    check(season_change_part_read(in, at, 4) == 0, "a stored goal count of 255: damaged");
    caps_wide_reset();
}

static void coaches_test(void)
{
    for (unsigned form=2;form<=4;form++) {
        season_change_reset();caps_wide_reset();
        if(form>=3)for(unsigned k=0;k<25;k++)caps_wide_add(31,255);
        if(form==4)goals_wide_add(31,255,45);
        for(unsigned i=0;i<1000;i++)if(!coach_assignment_set(7,i,(uint8_t)(i%32)))check(0,"store coach assignment");
        uint32_t n=season_change_part_size();
        uint8_t *in=malloc(n+16),*out=malloc(n+16);
        memset(in,MARK,n+16);season_change_part_write(in);
        int guard=1;for(unsigned i=0;i<16;i++)if(in[n+i]!=MARK)guard=0;
        check(guard,"coach suffix stays within advertised part size");
        check(season_change_part_form()==(int)form,"coach suffix preserves existing caps/goals form");
        check(season_change_part_read(in,n,form),"read season/caps/coaches together");
        uint8_t mask=0;
        check(coach_assignment_get(7,999,&mask) && mask==999%32,"last of 1000 coach masks restored");
        check((form<3 || caps_wide_full(31,255)==280) && (form<4 || goals_wide_full(31,255)==300),"coach suffix preserves caps and goals");
        memset(out,MARK,n+16);season_change_part_write(out);
        check(season_change_part_size()==n && !memcmp(in,out,n),"coach masks round-trip in complete season part");
        in[n-20]^=1;
        check(!season_change_part_read(in,n,form),"damaged coach checksum rejected");
        check(!coach_assignment_get(7,999,&mask),"bad suffix clears stale assignments");
        free(in);free(out);
    }
}

static void youth_test(void)
{
 for(unsigned form=2;form<=4;form++){
  season_change_reset();caps_wide_reset();
  if(form>=3)for(unsigned k=0;k<25;k++)caps_wide_add(31,255);
  if(form>=4)goals_wide_add(31,255,45);
  check(coach_assignment_set(7,9,31),"set coach with youth suffix");
  for(unsigned i=0;i<1000;i++)check(club_team_move(7,i,i%6,12),"store 1000 squad assignments");
  for(unsigned t=CLUB_U20;t<CLUB_TEAMS;t++){
   YouthTactics *ys=youth_tactics_get(7,t,1);check(ys!=NULL,"allocate independent youth tactic");
   youth_record_put(ys->record,2,t);youth_record_put(ys->record,0x52,t);
   uint8_t block[YOUTH_TACTIC_SIZE];memset(block,(int)t,sizeof block);
   check(youth_tactics_block_set(ys,block),"store independent youth tactic block");
  }
  YouthEntrant entrants[]={{7,1},{8,1},{9,2}};
  check(youth_leagues_begin(2026,entrants,3),"create leagues with tactics suffix");
  YouthFixture match;check(youth_league_fixture(0,CLUB_U20,0,0,&match),"calendar fixture exists");
  check(youth_league_record_on(&match,2,1,match.date+7),"store supplied completed-match result");
  academy_reset();academies=calloc(1,sizeof *academies);academy_count=academy_capacity=1;
  academies[0]=(AcademyYear){7,2026,8,2025};
  uint32_t n=season_change_part_size();uint8_t *in=malloc(n+16),*out=malloc(n+16);
  memset(in,MARK,n+16);season_change_part_write(in);
  int guard=1;for(unsigned i=0;i<16;i++)if(in[n+i]!=MARK)guard=0;
  check(guard,"youth suffix respects season part bounds");
  check(season_change_part_form()==(int)form,"youth suffix preserves form");
  check(season_change_part_read(in,n,form),"read season/caps/coaches/youth together");
  check(academy_count==1 && academies[0].club==7 && academies[0].year==2026 && academies[0].created==8,"academy event survives the complete season save chain");
  uint8_t mask=0;check(coach_assignment_get(7,9,&mask) && mask==31,"coach footer survives youth footer");
  check(club_team_current(7,999,0,12)==999%6,"last youth assignment restored");
  for(unsigned t=CLUB_U20;t<CLUB_TEAMS;t++){
   YouthTactics *ys=youth_tactics_get(7,t,0);
   check(ys && youth_record_id(ys->record,2)==t && ys->tactic && ys->tactic[50]==t,"youth formation/selection survives complete save");
  }
  check(youth_league_fixture(0,CLUB_U20,0,0,&match) && match.played_date==match.date+7,"actual recovery date survives full season save");
  YouthStanding standings[16];check(youth_leagues_season()==2026 && youth_league_table(0,CLUB_U20,standings)==2 && standings[0].points==3,"league result and standings survive full season save");
  season_change_part_write(out);check(season_change_part_size()==n && !memcmp(in,out,n),"whole season with youth round-trips");
  in[n-20]^=1;check(!season_change_part_read(in,n,form),"corrupt youth footer rejected");
  check(!club_team_has_assignments(7),"corrupt youth footer clears stale assignments");
  free(in);free(out);
 }
}

static void intake_test(void)
{
 for(unsigned form=2;form<=4;form++){
  season_change_reset();caps_wide_reset();
  if(form>=3)for(unsigned k=0;k<25;k++)caps_wide_add(31,255);
  if(form>=4)goals_wide_add(31,255,45);
  check(club_team_move(7,31,CLUB_U14,12),"assign imported youth player");
  uint8_t identity[32]={1};
  check(intake_ledger_reserve(1) && intake_ledger_record(identity,31),"persist successful intake identity");
  uint32_t n=season_change_part_size();uint8_t *in=malloc(n+16),*out=malloc(n+16);
  memset(in,MARK,n+16);season_change_part_write(in);
  int guard=1;for(unsigned i=0;i<16;i++)if(in[n+i]!=MARK)guard=0;
  check(guard,"intake suffix respects complete season allocation");
  check(season_change_part_read(in,n,form),"intake ledger loads after original season and youth suffixes");
  uint32_t staff=UINT32_MAX;
  check(intake_ledger_find(identity,&staff) && staff==31,"identity survives reload, suppressing repeated insertion");
  check(club_team_current(7,31,0,12)==CLUB_U14,"imported player's Under 14 assignment survives reload");
  season_change_part_write(out);
  check(season_change_part_size()==n && !memcmp(in,out,n),"intake season part exact byte roundtrip");
  in[n-20]^=1;check(!season_change_part_read(in,n,form),"damaged intake checksum rejects complete season part");
  check(!intake_ledger_count() && !club_team_has_assignments(7),"damaged intake part clears ledger and youth state");
  free(in);free(out);
 }
}

int key_comp_entry_count(void);
uint32_t key_comp_entry(int i,int *slot,int *other);
void f_0060efd0(void);
static void translated_key_test(void)
{
 g_mem=calloc(1,0x1000000);int slot,other;uint32_t key=key_comp_entry(0,&slot,&other),rec=0x100000;
 strcpy((char*)g_mem+key,"English Key");wr32(g_mem,0xae23d0,rec);wr32(g_mem,0xae2378,1);
 strcpy((char*)g_mem+rec+4,"Nome italiano");season_change_rename(rec,"English Key");
 cpu.esp=0x300000;wr32(g_mem,cpu.esp+4,rec+4);wr32(g_mem,cpu.esp+8,0);f_0060efd0();
 check(!strcmp(matched_name,"English Key"),"English key survives a remembered Italian original on reload");
 season_change_reset();strcpy((char*)g_mem+rec+4,"English Key");season_change_rename(rec,"Season display");
 cpu.esp=0x300000;wr32(g_mem,cpu.esp+4,rec+4);f_0060efd0();
 check(!strcmp(matched_name,"English Key")&&rd32(g_mem,0x300004)==rec+4,"renamed season competition still uses its original English key and restores the argument");
 season_change_reset();free(g_mem);g_mem=NULL;
}
static void regen_test(void)
{
 season_change_reset();g_mem=calloc(1,0x1000000);uint32_t staff=0x10000;
 wr32(g_mem,0xae2364,10);wr32(g_mem,staff,1);wr32(g_mem,staff+0x10,1234);
 regen_origin_record(staff,"Heung-Min Son");
 wr32(g_mem,staff+0x61,0x20000);wr8(g_mem,0x20000+0x11,20);wr8(g_mem,0x20000+0x13,20);wr8(g_mem,0x20000+0x17,20);wr8(g_mem,0x20000+0x19,20);
 check(role_editor_remove(staff,2,4),"record a single removed role/lane");
 wr32(g_mem,0xae23bc,staff-110);wr32(g_mem,0xae23c4,0x20000);wr32(g_mem,0xae236c,1);wr16(g_mem,0xae2c92,2001);
 attribute_trends_begin(staff);check(attribute_trends_tail_size()>24,"record profile history beside other save suffixes");
 uint16_t hidden[HIDDEN_SEARCH_COUNT];hidden_search_get(9,0,hidden);hidden[11]=150;hidden_search_set(9,0,hidden);
 uint8_t market_tail[56]={0};put32(market_tail,1);put32(market_tail+4,1);
 const uint32_t market_fields[]={1,2,1234,5678,1,42,40,3};for(unsigned i=0;i<8;i++)put32(market_tail+8+i*4,market_fields[i]);
 uint32_t market_hash=2166136261u;for(unsigned i=0;i<40;i++)market_hash=(market_hash^market_tail[i])*16777619u;
 put32(market_tail+40,40);put32(market_tail+44,market_hash);memcpy(market_tail+48,"GOLDMRKT",8);
 check(player_market_tail_read(market_tail,sizeof market_tail,0),"pending all-club offer seeded beside the existing suffixes");
 uint32_t n=season_change_part_size(),form=season_change_part_form();uint8_t *p=malloc(n+16),*q=malloc(n+16);
 memset(p,0xa5,n+16);season_change_part_write(p);
 for(unsigned i=0;i<16;i++)check(p[n+i]==0xa5,"regen suffix stays within allocated season part");
 season_change_reset();check(season_change_part_read(p,n,form),"season part reads regen suffix");
 check(player_market_tail_size()==56,"pending all-club offer survives the full season-part chain");
 check(attribute_trends_tail_size()>24,"profile history survives the full native season-part chain");
 check(!role_editor_allowed(staff,2,4)&&role_editor_allowed(staff,4,4),"role exclusions survive full season-part roundtrip without removing another role");
 hidden_search_get(9,0,hidden);check(hidden[11]==150,"hidden search survives full season-part roundtrip beside regen data");
 check(regen_origin_name(staff)&&!strcmp(regen_origin_name(staff),"Heung-Min Son"),"regen origin survives full season-part roundtrip");
 season_change_part_write(q);check(!memcmp(p,q,n),"full regen season part writes identical bytes");
 p[n-12]^=1;check(!season_change_part_read(p,n,form),"corrupt regen suffix rejected");
 free(p);free(q);season_change_reset();free(g_mem);g_mem=NULL;
}
int main(void)
{
    char text[200];
    g_mem=calloc(1,0x1000000);
    if(!g_mem)return 1;
    season_change_reset();initialized_count=0;season_change_new_game();
    check(season_change_point()==2001&&initialized_year==2001&&initialized_count==1,
          "ordinary start initializes its season once");
    uint8_t advanced[ROOM];uint32_t advanced_n=make_part(advanced,0);
    check(season_change_part_read(advanced,advanced_n,2),"load state reached during extended creation");
    initialized_count=0;season_change_new_game();
    check(season_change_point()==2002&&initialized_year==2002&&initialized_count==1,
          "following-year start preserves advanced point and initializes current rules");
    selected_start_year=2002;put32(advanced+advanced_n-4,2003);
    check(season_change_part_read(advanced,advanced_n,2),"extended later start restores reached season");
    initialized_count=0;season_change_new_game();
    check(season_change_point()==2003&&initialized_year==2003&&initialized_count==1,
          "later start does not rewind the already reached following season");
    selected_start_year=2001;
    free(g_mem);g_mem=NULL;
    for (uint32_t len = 0; len < 16; len++) {
        uint8_t in[ROOM], out[ROOM];
        uint32_t n = make_part(in, len);
        season_change_reset();
        int read = season_change_part_read(in, n, 2);
        uint32_t size = season_change_part_size();
        memset(out, MARK, sizeof out);
        if (read && size <= ROOM) season_change_part_write(out);
        int past = 0;
        for (uint32_t i = size; i < ROOM; i++)
            if (out[i] != MARK) past++;
        /* The block of add_part: 16 bytes of head, then this part. */
        snprintf(text, sizeof text, "news text of %2u bytes: block of %u bytes (mod 16 = %2u), size %u, "
                 "%d bytes written past it, same bytes back", len, 16 + size, (16 + size) % 16, size, past);
        check(read == 1 && size == n && !past && !memcmp(in, out, n), text);
    }
    /* 0.6.2 faults 23 and 31: a part with news in each season from 2001 to 2301 (301 seasons, more than 200) and the
     * season point 2301 reads back, and writes the same bytes. Up to 0.6.1 the read refused more than 200 seasons and
     * a season or point after 2100. */
    {
        static uint8_t in[16384], out[16384];
        uint32_t at = put32(in, 301);
        for (uint32_t y = 2001; y <= 2301; y++) {
            at += put32(in + at, y);
            at += put32(in + at, 1);
            at += put32(in + at, 3);
            memcpy(in + at, "abc", 3);
            at += 3;
        }
        at += put32(in + at, 0);
        at += put32(in + at, 2301);
        season_change_reset();
        int read = season_change_part_read(in, at, 2);
        uint32_t size = season_change_part_size();
        if (read && size <= sizeof out) season_change_part_write(out);
        snprintf(text, sizeof text, "news in 301 seasons, 2001 to 2301, season point 2301: read %d, size %u of %u, "
                 "same bytes back", read, size, at);
        check(read == 1 && size == at && !memcmp(in, out, at), text);
        put32(in, 302);
        season_change_reset();
        check(season_change_part_read(in, at, 2) == 0, "a news count larger than the part holds: damaged");
    }
    translated_key_test();
    caps_test();
    goals_test();
    coaches_test();
    youth_test();
    intake_test();
    regen_test();
    season_change_reset();
    caps_wide_reset();
    check(season_change_part_size() == 0, "after a reset: no part");
    printf("%s\n", failures ? "FAIL" : "PASS");
    return failures ? 1 : 0;
}

void historical_intake_processing(int active){(void)active;}

void season_work_begin(void){}
void season_work_end(void){}

void database_integrity_loaded(void){}
