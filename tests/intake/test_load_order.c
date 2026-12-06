#define _POSIX_C_SOURCE 200809L
/* Exercise the actual saved-game wrapper and actual dynamic roster storage.
 * The original load and intake lifecycle are service doubles; intake deliberately
 * needs the 51st squad slot, so running it while load storage is frozen fails. */
#include "win.h"
#include "season.h"
#include "season_change.h"
#include "season_load_check.h"
#include "roster_slots.h"
#include "options.h"
#include "host.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>

uint64_t host_unix_time_us(void){static uint64_t now;return ++now;}
Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;
uint32_t rt_season_year = 2001;
enum { MEMORY = 0x1000000, CLUB = 0x100000, STAFF = 0x200000,
       STACK = 0x700000, HEAP = 0xc00000 };
static uint32_t allocation = HEAP;
static unsigned imported, original_calls, normalized;
static int load_result = 1, load_unwind;
static Cpu returned;

uint32_t rt_alloc_zero(uint32_t bytes)
{
    uint32_t p = allocation;
    allocation += (bytes + 15) & ~15u;
    assert(allocation < MEMORY);
    memset(g_mem + p, 0, bytes);
    return p;
}
void rt_free(uint32_t p) { assert(p >= HEAP && p < allocation); }
void rt_fatal(const char *fmt, ...) { (void)fmt; abort(); }
void rt_club_coach_reset(void) {}
void rt_club_coach_freeze(int entering) { (void)entering; }
void season_dates_forget(void) {}
void caps_wide_reset(void) {}
void season_change_reset(void) {}
void season_change_loaded(void) {}
static int intake_loading;
int historical_intake_prepare(const char *dir,int start_screen) { (void)dir; (void)start_screen; return 1; }
int historical_capacity_prepare(uint32_t count){assert(count==0);return 1;}

void o_0082a9c0(void)
{
    assert(intake_loading);
    original_calls++;
    /* Existing player pointers stand in for the completed original load. */
    for (uint32_t i = 0; i < 50; i++) {
        uint32_t p = STAFF + i * 110;
        wr32(g_mem, CLUB + 0xd7 + i * 4, p);
        wr32(g_mem, p + 0x39, CLUB);
    }
    rt_unwinding = load_unwind;
    cpu = (Cpu){(uint32_t)load_result, 2, 3, 4, STACK + 4, 6, 7, 8, 1};
    returned = cpu;
}

void season_records_normalize_saved_pyramid_names(void)
{
    assert(intake_loading && cpu.eax && !rt_unwinding);
    normalized++;
}

void season_records_assign_subteams(void) {}
void academy_new_game(void) {}

void historical_intake_loading(int active){intake_loading=active;}
void historical_intake_loaded(void)
{
    assert(intake_loading&&!rt_unwinding && cpu.eax && original_calls);
    /* An intake while frozen observes the fixed cache and cannot grow it. */
    uint32_t data = rt_club_roster_data(CLUB, 1);
    assert(data != CLUB + 0xd7);
    assert(rt_club_roster_capacity(CLUB) > 50);
    uint32_t p = STAFF + 50 * 110;
    rt_club_roster_write(CLUB, 50, p);
    wr32(g_mem, p + 0x39, CLUB);
    imported++;
}

/* The enabled season-code branch sees an original-format save without a
 * season save section. No archive I/O is needed for this load-order regression. */
int win_existing_file(const char *path, char *out, size_t room)
{ (void)path; (void)out; (void)room; return 0; }
int host_open(const char *p, int flags, int mode)
{ (void)p; (void)flags; (void)mode; abort(); }
long host_read(int fd, void *p, uint32_t n)
{ (void)fd; (void)p; (void)n; abort(); }
int64_t host_seek(int fd, int64_t off, int whence)
{ (void)fd; (void)off; (void)whence; abort(); }
int host_close(int fd) { (void)fd; abort(); }
int season_year_ok(int y) { return y >= 1900 && y <= 9999; }
int season_change_part_read(const uint8_t *p, uint32_t n, uint32_t version)
{ (void)p; (void)n; (void)version; abort(); }
int season_key_comps_missing(const char *const *names, int n, const char *(*name_at)(uint32_t), unsigned workers)
{ (void)workers; (void)names; (void)n; (void)name_at; abort(); }
uint32_t win_static_alloc(uint32_t n) { return rt_alloc_zero(n); }
uint32_t rt_callback(uint32_t target, int n, const uint32_t *args)
{ (void)target; (void)n; (void)args; abort(); }

static unsigned restores,snapshot_resets,created,intake_new;
static int creating_now,create_result=1,create_unwind;
int options_bool(OptionId id){(void)id;return 0;}
int options_enum(OptionId id){(void)id;return 2;}
void season_dates_at_create(void){}
void season_intl_at_create(void){}
void season_change_creating(int on){creating_now=on;}
void starting_players_restore(void){assert(created && !creating_now);restores++;}
void starting_players_reset(void){assert(restores==snapshot_resets+1);snapshot_resets++;}
void season_change_new_game(void){assert(restores==1 && snapshot_resets==1);}
void historical_intake_progress(uint32_t step,uint32_t total){assert(step<=total&&total==1000);}
void historical_intake_new_game(void){assert(restores==1 && snapshot_resets==1);intake_new++;}
int youth_leagues_sync(void){assert(intake_new==1);return 1;}
void o_00828110(void){assert(creating_now);created++;cpu.eax=(uint32_t)create_result;cpu.esp+=4;rt_unwinding=create_unwind;}
void f_00828110(void);
void f_0082a9c0(void);

static void fixture(void)
{
    rt_club_roster_reset();
    memset(g_mem, 0, MEMORY);
    wr32(g_mem, 0xae23b4, CLUB);
    wr32(g_mem, 0xae235c, 1);
    wr32(g_mem, CLUB, 0);
    wr32(g_mem, 0xae23bc, STAFF);
    wr32(g_mem, 0xae2364, 51);
    for (uint32_t i = 0; i < 51; i++) {
        wr32(g_mem, STAFF + i * 110, i);
        wr32(g_mem, STAFF + i * 110 + 0x61, 0x500000);
        g_mem[STAFF + i * 110 + 0x3d] = 11;
    }
    cpu = (Cpu){0, 0, 0, 0, STACK, 0, 0, 0, 0};
    strcpy((char *)g_mem + 0x600000, "game.sav");
    wr32(g_mem, STACK + 4, 0x600000);
    rt_unwinding = 0;
}

int main(int argc, char **argv)
{
    g_mem = calloc(1, MEMORY);
    assert(g_mem);
    if (argc > 1 && !strcmp(argv[1], "--season-code-off"))
        assert(!setenv("RECOMP_SEASON_CODE", "off", 1));
    else assert(!unsetenv("RECOMP_SEASON_CODE"));

    fixture();
    f_0082a9c0();
    assert(!intake_loading&&imported == 1 && original_calls == 1 && normalized == 1);
    assert(!memcmp(&cpu, &returned, sizeof cpu));
    assert(rt_club_roster_count(CLUB) == 51);
    assert(rd32(g_mem, STAFF + 50 * 110 + 0x39) == CLUB);

    fixture(); load_result = 0;
    f_0082a9c0();
    assert(!intake_loading&&imported == 1 && original_calls == 2 && normalized == 1);
    assert(!memcmp(&cpu, &returned, sizeof cpu));

    fixture(); load_result = 1; load_unwind = 1;
    f_0082a9c0();
    assert(!intake_loading&&imported == 1 && original_calls == 3 && normalized == 1 && rt_unwinding);
    assert(!memcmp(&cpu, &returned, sizeof cpu));
    /* Unwinding must still balance the roster freeze before returning. */
    rt_unwinding = 0;
    assert(rt_club_roster_data(CLUB, 1) != CLUB + 0xd7);
    assert(rt_club_roster_capacity(CLUB) > 50);
    rt_club_roster_reset();
    /* Restoring initial values belongs to completed creation, never load. */
    assert(!restores && !snapshot_resets);
    fixture();f_00828110();assert(restores==1 && snapshot_resets==1 && intake_new==1);
    fixture();create_result=0;f_00828110();assert(restores==1 && snapshot_resets==1);
    fixture();create_result=1;create_unwind=1;f_00828110();assert(restores==1 && snapshot_resets==1 && !creating_now);
    free(g_mem);
    puts("PASS saved-game intake after roster unfreeze, 51st slot, failure and unwind");
    return 0;
}

void historical_intake_processing(int active){(void)active;}

void database_integrity_loaded(void){}
