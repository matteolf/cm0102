/* Exercises the actual import-screen implementation with original-screen and
 * SDL services doubled. Workers run only when the test explicitly releases
 * them, so pending-frame and completion behaviour can be checked separately. */
#include "win.h"
#include "player_import_screen.h"
#include "../../src/recomp_rt/host.h"
#include "fake_sdl/SDL.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

Cpu cpu;
uint8_t *g_mem;
int rt_unwinding;
static RtFn screen_build, screen_input;
static int game_on, pushes, allocations, pick_result, picker_calls, frees;
static int create_fail, creates, joins, imports, preflights, reloads, reload_ok = 1;
char win_game_dir[1024]="/game";
static int prepares,settings;
const char *win_data_set_dir(void){return "/selected/database";}
int options_screen_open(int from){assert(from==1);settings++;return 1;}
int historical_intake_prebuild(const char *dir,char *report,unsigned room){assert(!strcmp(dir,"/selected/database"));prepares++;snprintf(report,room,"Database preparato su disco.");return 1;}
static int import_result = 1, long_report;
static int menu_count, back_enabled, sidebar_calls, game_input_calls, sidebar_handled;
static uint32_t last_label_bottom;
static char visible_report[1600];
static uint32_t returned_game_input = 9;
enum { STACK = 0x10000, SCRATCH = 0xf00000, WIDGETS = 0xb77c94u + 0xba95eu, CHOOSE = 0x7d41u };

struct SDL_Thread { int (*fn)(void *); void *data; int ran; int result; };
static SDL_Thread *pending;

int season_game_on(void) { return game_on; }
uint32_t win_static_alloc(uint32_t bytes)
{
    assert(bytes == 1600 + 8*0xd4); allocations++; return SCRATCH;
}
uint32_t rt_host_fn(const char *name, RtFn fn)
{
    if (!strcmp(name, "player_import_build")) { screen_build = fn; return 0x63000000; }
    assert(!strcmp(name, "player_import_input")); screen_input = fn; return 0x63000004;
}
uint32_t rt_callback(uint32_t fn, int count, const uint32_t *args)
{
    uint32_t result = 0;
    switch (fn) {
    case 0x7fe600:
        assert(count == 5 && cpu.ecx == 0xb74450u);
        assert(args[0] == 0x63000000 && args[1] == 0x63000004);
        assert(!args[2] && !args[3] && !args[4]); pushes++; break;
    case 0x41c0d0: assert(count == 1); break;
    case 0x803f30:
        assert(count == 3 && !strcmp(win_str(args[2]), "Championship Manager: Gold Edition")); break;
    case 0x75db00: assert(count == 2 && args[0] == 4); break;
    case 0x803f80:
        assert(count == 2 && !strcmp(win_str(args[0]), "Importa giocatori")); break;
    case 0x803fd0:
        assert(count == 11 && ((args[0] == 120 && args[2] == 445)||(args[0]==460&&args[2]==785)));
        /* Original 0x5ee373..0x5ee3a2 copies this text without a bound into
         * widget+0x80; the next fields start at +0x180. Enforce that real ABI
         * limit rather than letting a permissive mock hide memory corruption. */
        assert(strlen(win_str(args[9])) <= 255);
        assert(args[3] <= 420);
        if(args[0]==120){assert(args[1]>last_label_bottom);last_label_bottom=args[3];}
        if (args[0]==120 && args[1] >= 215) {
            assert(strlen(visible_report) + strlen(win_str(args[9])) < sizeof visible_report);
            strcat(visible_report, win_str(args[9]));strcat(visible_report," ");
        }
        break;
    case 0x5ed300:
        assert(count == 11 && args[4] == 2 && args[5] == 2 && (args[7] == 4||args[7]==3));
        if(args[0]==460){assert(rd32(g_mem,args[8]+0xcc)==0x7d45);assert(rd32(g_mem,args[8]+0xd4+0xcc)==0x7d46);assert(rd32(g_mem,args[8]+2*0xd4+0xcc)==0x7d47);assert(rd32(g_mem,args[8]+3*0xd4+0xcc)==0x7d48);menu_count++;break;}
        assert(!strcmp(win_str(args[8] + 4), "Avvia preparatore"));
        assert(rd32(g_mem, args[8] + 0xcc) == CHOOSE);
        assert(rd32(g_mem,args[8]+0xd4+0xcc)==0x7d42);
        assert(rd32(g_mem,args[8]+2*0xd4+0xcc)==0x7d43);
        assert(rd32(g_mem,args[8]+3*0xd4+0xcc)==0x7d44);menu_count++; break;
    case 0x5edcc0: assert(count == 2 && !args[1]); back_enabled = (int)args[0]; break;
    case 0x7615d0: assert(count == 1); sidebar_calls++; result = sidebar_handled; break;
    case 0x7643d0: assert(count == 1); game_input_calls++; result = returned_game_input; break;
    default: fprintf(stderr, "Unexpected original callback %x\n", fn); abort();
    }
    /* invoke() must restore the caller's registers after original callbacks. */
    memset(&cpu, 0xc3, sizeof cpu);
    return result;
}

int host_pick_zip_files(const char *title, char ***paths, size_t *count)
{
    assert(!strcmp(title, "Importa giocatori")); picker_calls++;
    *paths = NULL; *count = 0;
    if (pick_result == 1) {
        *paths = calloc(2, sizeof **paths); assert(*paths);
        (*paths)[0] = strdup("/tmp/November 2007.zip");
        (*paths)[1] = strdup("/tmp/K\xc3\xb6ln 2025.zip");
        assert((*paths)[0] && (*paths)[1]); *count = 2;
    }
    return pick_result;
}
void host_free_paths(char **paths, size_t count)
{
    assert(paths && (count == 1||count==2)); frees++;
    for (size_t i = 0; i < count; i++) free(paths[i]);
    free(paths);
}
int player_import_archives(const char *const *paths, size_t count, char *report, size_t room)
{
    assert(pending && !pending->ran && count == 2);
    assert(!strcmp(paths[0], "/tmp/November 2007.zip"));
    assert(!strcmp(paths[1], "/tmp/K\xc3\xb6ln 2025.zip"));
    imports++;
    if (long_report) { memset(report, 'x', room - 1); report[room - 1] = 0; }
    else snprintf(report, room, "%s", import_result ? "Importati 2 archivi." : "Archivio non valido.");
    return import_result;
}
static int csv_imports,exports,folder_opens;
int host_pick_csv_file(const char *title,char ***paths,size_t *count)
{
 assert(!strcmp(title,"Re-importa CSV"));*paths=NULL;*count=0;
 if(pick_result==1){*paths=calloc(1,sizeof **paths);(*paths)[0]=strdup("/tmp/correzioni.csv");*count=1;}
 return pick_result;
}
int player_import_csv(const char *path,char *report,size_t room){assert(pending&&!pending->ran);assert(!strcmp(path,"/tmp/correzioni.csv"));csv_imports++;snprintf(report,room,"CSV corretto.");return 1;}
int player_import_export_csv(char *report,size_t room){assert(pending&&!pending->ran);exports++;snprintf(report,room,"CSV esportato.");return 1;}
int player_import_folder(char *out,size_t room){snprintf(out,room,"/tmp/PlayerImports");return 1;}
void player_import_history(char *out,size_t room){snprintf(out,room,"Importati completamente\nNessuno ZIP\nIn parte - da correggere\nTest.zip: 2");}
int host_open_folder(const char *path){assert(!strcmp(path,"/tmp/PlayerImports"));folder_opens++;return 1;}
int seasons_db_preflight(char *report, size_t room)
{
    preflights++; snprintf(report, room, "Controlli database completati."); return 1;
}
int historical_intake_reload(void) { assert(!pending); reloads++; return reload_ok; }
SDL_Thread *SDL_CreateThread(int (*fn)(void *), const char *name, void *data)
{
    assert(!strcmp(name, "player-import") && !pending); creates++;
    if (create_fail) return NULL;
    pending = calloc(1, sizeof *pending); assert(pending);
    pending->fn = fn; pending->data = data; return pending;
}
void SDL_WaitThread(SDL_Thread *thread, int *result)
{
    assert(thread == pending && thread->ran); joins++;
    if (result) *result = thread->result;
    free(thread); pending = NULL;
}
int SDL_AtomicSet(SDL_atomic_t *value, int n) { int old = value->value; value->value = n; return old; }
int SDL_AtomicGet(SDL_atomic_t *value) { return value->value; }
const char *SDL_GetError(void) { return "thread unavailable"; }

static void reset_cpu(void)
{
    cpu = (Cpu){.eax = 17, .ecx = 23, .edx = 29, .ebx = 31, .esp = STACK,
                .ebp = 37, .esi = 41, .edi = 43, .df = 0};
    wr32(g_mem, STACK, 0x40000000);
}
static void frame(int expected_menu, int expected_back)
{
    menu_count = 0; back_enabled = -1; visible_report[0] = 0; last_label_bottom = 0;
    reset_cpu(); screen_build();
    assert(cpu.eax == 0 && cpu.esp == STACK + 4 && cpu.ecx == 23 && cpu.ebx == 31);
    assert(menu_count == expected_menu*2 && back_enabled == expected_back);
}
static void press(uint32_t id, uint32_t expected_return)
{
    reset_cpu(); wr32(g_mem, STACK + 4, 7); wr16(g_mem, WIDGETS + 7 * 0x18c + 8, id);
    screen_input(); assert(cpu.eax == expected_return && cpu.esp == STACK + 4 && cpu.ecx == 23);
}
static void run_worker(void)
{
    assert(pending && !pending->ran);
    pending->result = pending->fn(pending->data); pending->ran = 1;
}

static int clean_calls;
int player_import_prepare_catalog(char *report,size_t room){assert(pending&&!pending->ran);clean_calls++;snprintf(report,room,"Pulizia 01-01-1980 completata.");return 1;}
static int compact_calls;
int player_import_compact(char *report,size_t room){assert(pending&&!pending->ran);compact_calls++;snprintf(report,room,"Riduzione spazio: 2 file compressi.");return 1;}

int player_import_remove_existing(const char *base,char *report,size_t room)
{assert(!strcmp(base,"/selected/database"));snprintf(report,room,"Gia presenti rimossi.");return 1;}
static int external_result=1,external_calls;
int host_run_player_preparer(const char *program,const char *base)
{
 assert(pending&&!pending->ran);
 assert(!strcmp(program,"/game/add from downloaded database.exe"));
 assert(!strcmp(base,"/selected/database"));external_calls++;return external_result;
}
int main(void)
{
 g_mem=calloc(1,0x1000000);assert(g_mem);
 game_on=1;player_import_screen_open();assert(!allocations&&!pushes);
 game_on=0;reset_cpu();player_import_screen_open();assert(allocations==1&&pushes==1);frame(1,1);
 int old_picker=picker_calls;
 /* The game remains responsive while a separate process performs preparation.
  * Only successful completion refreshes the new-career catalogue. */
 int before_reload=reloads;
 press(CHOOSE,0xfffffff5u);assert(pending);frame(0,0);run_worker();press(0,0xfffffff5u);frame(1,1);
 assert(external_calls==1&&!imports&&picker_calls==old_picker&&reloads==before_reload+1);
 assert(strstr(visible_report,"Dati elaborati aggiornati"));
 for(int result=-1;result<=2;result++){
  if(result==1)continue;external_result=result;before_reload=reloads;
  press(CHOOSE,0xfffffff5u);frame(0,0);run_worker();press(0,0xfffffff5u);frame(1,1);
  assert(reloads==before_reload&&!imports&&picker_calls==old_picker);
  assert(strstr(visible_report,result<0?"Impossibile avviare":result==2?"annullata":"non completata"));
 }
 external_result=1;reload_ok=0;
 press(CHOOSE,0xfffffff5u);run_worker();press(0,0xfffffff5u);frame(1,1);assert(strstr(visible_report,"Riavvia"));reload_ok=1;
 /* Existing prepared data can be cleaned on demand, without opening ZIPs. */
 press(0x7d42,0xfffffff5u);assert(pending);frame(0,0);run_worker();press(0,0xfffffff5u);frame(1,1);
 assert(prepares==1&&clean_calls==1&&compact_calls==1&&!imports&&picker_calls==old_picker);
 press(0x7d43,0xfffffff5u);run_worker();press(0,0xfffffff5u);assert(preflights==1);
 press(0x7d44,(uint32_t)-4);assert(settings==1);
 game_on=1;int before=pushes;player_import_screen_open();assert(pushes==before);
 free(g_mem);puts("PASS import screen never parses ZIPs; external process success/failure/cancel, catalogue refresh, prepared catalogue cleanup, preflight and live-game guard");return 0;
}
