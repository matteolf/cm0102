/* Explicit import screen on the original screen stack, following database.c:
 * 0x7fe600 push, 0x5ed300 menu, 0x803fd0 text, 0x7615d0/0x7643d0 input.
 * Archive parsing and persistent preflight run on a worker. Only the main
 * thread calls original functions or changes the loaded-catalogue generation. */
#include "player_import_screen.h"
#include "player_import.h"
#include "historical_intake.h"
#include "seasons_db.h"
#include "season.h"
#include "win.h"
#include "../host.h"
#include <SDL.h>

#define SCREENS 0xb74450u
#define TOP_NODE (SCREENS + 0x7d4u + 0x0eu)
#define WIDGETS (0xb77c94u + 0xba95eu)
#define ITEM_SIZE 0xd4u
#define CHOOSE_ID 0x7d41u
#define PREPARE_ID 0x7d42u
#define CHECK_ID 0x7d43u
#define SETTINGS_ID 0x7d44u
#define HEADING_RED 0xae31a8u
#define TEXT_LIGHT 0xae3184u
#define REBUILD 0xfffffff5u

static uint32_t scratch;
static char status[1400];
static char worker_report[1400];
static char **selected;
static size_t selected_count;
static SDL_Thread *worker;
static SDL_atomic_t completed;
static int import_ok, restart_required, operation;
static char prepare_dir[1400];

static uint32_t invoke(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    if (!rt_unwinding) cpu = saved;
    return r;
}

static uint32_t text(const char *s)
{
    win_put_str(scratch, s, 1600);
    return scratch;
}

static void label(int y1, int y2, const char *s, uint32_t font)
{
    /* 0x5ee373..0x5ee3a2 copies text into the widget's fixed 256-byte
     * buffer without a bound. Wrap host reports into small original labels. */
    for (int y = y1; *s && y + 22 <= y2; y += 23) {
        char line[101];
        size_t n = strcspn(s, "\n");
        if (n > 100) {
            n = 100;
            for (size_t i = n; i > 65; --i)
                if (s[i] == ' ') { n = i; break; }
        }
        memcpy(line, s, n);
        line[n] = 0;
        s += n;
        if (*s == '\n') ++s;
        while (*s == ' ') ++s;
        if (*s && y + 45 > y2)
            snprintf(line, sizeof line, "Altri dettagli nel log del gioco.");
        uint32_t a[] = {120, (uint32_t)y, 770, (uint32_t)(y + 22), 1, 0, 1, font,
                        rd16(g_mem, TEXT_LIGHT), text(line), 0};
        invoke(0x803fd0u, SCREENS, 11, a);
    }
}

static void build(void)
{
    uint32_t node = rd32(g_mem, TOP_NODE), prev = node ? rd32(g_mem, node + 0x1f4) : 0;
    char picture[260] = "";
    if (prev) snprintf(picture, sizeof picture, "%.259s", win_str(prev + 0x1fc));
    invoke(0x41c0d0u, 0, 1, (uint32_t[]){text(picture)});
    invoke(0x803f30u, SCREENS, 3,
           (uint32_t[]){rd16(g_mem, HEADING_RED), rd16(g_mem, TEXT_LIGHT), text("Championship Manager: Gold Edition")});
    invoke(0x75db00u, 0, 2, (uint32_t[]){4, 0});
    invoke(0x803f80u, SCREENS, 2, (uint32_t[]){text("Importa giocatori"), 0});
    label(145, 205, "Scegli uno o piu ZIP dei database. I giocatori vengono importati una sola volta.\n"
          "Gli archivi gia importati vengono saltati; puoi aggiungerne altri in seguito.", 2);
    label(215, restart_required ? 390 : 405, status, 2);
    if (restart_required) label(392, 420, "Riavvia il gioco per usare i dati importati.", 2);
    if (!worker) {
        uint32_t item = scratch + 1600;
        static const char *const labels[]={"Seleziona ZIP","Prepara database","Controlla database","Impostazioni"};
        static const uint32_t ids[]={CHOOSE_ID,PREPARE_ID,CHECK_ID,SETTINGS_ID};
        memset(g_mem + item, 0, 4*ITEM_SIZE);
        for(unsigned i=0;i<4;i++){
            uint32_t row=item+i*ITEM_SIZE;wr16(g_mem,row,0xffff);
            win_put_str(row+4,labels[i],0xc8);wr32(g_mem,row+0xcc,ids[i]);
        }
        invoke(0x5ed300u, 0, 11, (uint32_t[]){140, 425, 750, 515, 2, 2, 3, 4, item, 0, 0});
    }
    invoke(0x5edcc0u, 0, 2, (uint32_t[]){worker ? 0u : 1u, 0});
    rt_ret_cdecl(0);
}

static int import_worker(void *unused)
{
    (void)unused;
    if(operation==1){
        import_ok=historical_intake_prebuild(prepare_dir,worker_report,sizeof worker_report);
        SDL_AtomicSet(&completed,1);return 0;
    }
    if(operation==2){
        seasons_db_preflight(worker_report,sizeof worker_report);import_ok=1;
        SDL_AtomicSet(&completed,1);return 0;
    }
    /* Leave room for the preflight result and an actionable reload notice. */
    import_ok = player_import_archives((const char *const *)selected, selected_count, worker_report, 1000);
    if (import_ok) {
        char preflight[256];
        seasons_db_preflight(preflight, sizeof preflight);
        size_t n = strlen(worker_report);
        if (n < sizeof worker_report - 3)
            snprintf(worker_report + n, sizeof worker_report - n, "\n%s", preflight);
    }
    host_free_paths(selected, selected_count);
    selected = NULL;
    selected_count = 0;
    SDL_AtomicSet(&completed, 1); /* publishes status/import_ok to the main thread */
    return 0;
}

static void input(void)
{
    if (worker) {
        if (SDL_AtomicGet(&completed)) {
            SDL_WaitThread(worker, NULL);
            worker = NULL;
            snprintf(status, sizeof status, "%s", worker_report);
            restart_required = operation==0 && import_ok && !historical_intake_reload();
            if (restart_required) {
                size_t n = strlen(status);
                if (n < sizeof status - 2)
                    snprintf(status + n, sizeof status - n, "\nRiavvia il gioco per usare i dati importati.");
            }
            fprintf(stderr, "recomp: manual player import: %s\n", status);
            rt_ret_cdecl(REBUILD);
        } else rt_ret_cdecl(0);
        return;
    }
    int clicked = (int16_t)rt_arg(0);
    uint32_t id = clicked >= 0 && clicked < 1200
                    ? rd16(g_mem, WIDGETS + (uint32_t)clicked * 0x18c + 8) : 0;
    if(id==SETTINGS_ID){options_screen_open(1);rt_ret_cdecl((uint32_t)-4);return;}
    if(id==PREPARE_ID || id==CHECK_ID){
        operation=id==PREPARE_ID?1:2;restart_required=0;
        const char *dir=win_data_set_dir();
        if(dir&&*dir)snprintf(prepare_dir,sizeof prepare_dir,"%s",dir);
        else snprintf(prepare_dir,sizeof prepare_dir,"%s/Data",win_game_dir);
        snprintf(status,sizeof status,"Preparazione e controlli in corso. Puoi attendere qui prima di creare la partita.");
        SDL_AtomicSet(&completed,0);worker=SDL_CreateThread(import_worker,"player-import",NULL);
        if(!worker)snprintf(status,sizeof status,"Impossibile avviare la preparazione: %s",SDL_GetError());
        rt_ret_cdecl(REBUILD);return;
    }
    if (id == CHOOSE_ID) {
        operation=0;
        int picked = host_pick_zip_files("Importa giocatori", &selected, &selected_count);
        if (picked > 0) {
            restart_required = 0;
            SDL_AtomicSet(&completed, 0);
            snprintf(status, sizeof status, "Importazione in corso. Attendi il riepilogo prima di iniziare una partita.");
            worker = SDL_CreateThread(import_worker, "player-import", NULL);
            if (!worker) {
                host_free_paths(selected, selected_count);
                selected = NULL;
                selected_count = 0;
                snprintf(status, sizeof status, "Impossibile avviare l'importazione: %s", SDL_GetError());
            }
        } else if (picked < 0)
            snprintf(status, sizeof status, "Impossibile aprire la selezione ZIP. Su Linux servono zenity o kdialog.");
        rt_ret_cdecl(REBUILD);
        return;
    }
    uint32_t a = rt_arg(0);
    uint32_t r = invoke(0x7615d0u, 0, 1, &a);
    if (!r) r = invoke(0x7643d0u, 0, 1, &a);
    rt_ret_cdecl(r);
}

void player_import_screen_open(void)
{
    if (season_game_on()) return;
    if (!scratch) scratch = win_static_alloc(1600 + 4*ITEM_SIZE);
    if (!worker)
        snprintf(status, sizeof status, "I dati vengono conservati nel database locale.\n"
                 "Nelle partite i giocatori restano nascosti fino all'eta minima di 12 anni.\n"
                 "Usa Prepara database prima di iniziare: la copia preparata resta su disco.\n"
                 "Impostazioni e controlli sono disponibili qui prima della partita.");
    uint32_t a[] = {rt_host_fn("player_import_build", build), rt_host_fn("player_import_input", input), 0, 0, 0};
    invoke(0x7fe600u, SCREENS, 5, a);
}
