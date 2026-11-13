/* Explicit import screen on the original screen stack, following database.c:
 * 0x7fe600 push, 0x5ed300 menu, 0x803fd0 text, 0x7615d0/0x7643d0 input.
 * Archive parsing and persistent preflight run on a worker. Only the main
 * thread calls original functions or changes the loaded-catalogue generation. */
#include "player_import_screen.h"
#include "player_import.h"
#include "historical_intake.h"
#include "seasons_db.h"
#include "season.h"
#include "cp1252.h"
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
#define EXPORT_ID 0x7d45u
#define COMPACT_ID 0x7d48u
#define CSV_ID 0x7d46u
#define FOLDER_ID 0x7d47u
#define HEADING_RED 0xae31a8u
#define TEXT_LIGHT 0xae3184u
#define REBUILD 0xfffffff5u

static uint32_t scratch;
static char status[1400];
static char history[1800];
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
    char converted[1600];cp1252_from_utf8(converted,sizeof converted,s);
    win_put_str(scratch, converted, 1600);
    return scratch;
}

static void label_at(int left,int right,int width,int y1, int y2, const char *s, uint32_t font)
{
    /* 0x5ee373..0x5ee3a2 copies text into the widget's fixed 256-byte
     * buffer without a bound. Wrap host reports into small original labels. */
    for (int y = y1; *s && y + 22 <= y2; y += 23) {
        char line[101];
        size_t n = strcspn(s, "\n");
        if (n > (size_t)width) {
            n = (size_t)width;
            for (size_t i = n; i > (size_t)(width*2/3); --i)
                if (s[i] == ' ') { n = i; break; }
        }
        memcpy(line, s, n);
        line[n] = 0;
        s += n;
        if (*s == '\n') ++s;
        while (*s == ' ') ++s;
        if (*s && y + 45 > y2)
            snprintf(line, sizeof line, "Altri dettagli nel log del gioco.");
        uint32_t a[] = {(uint32_t)left, (uint32_t)y, (uint32_t)right, (uint32_t)(y + 22), 1, 0, 1, font,
                        rd16(g_mem, TEXT_LIGHT), text(line), 0};
        invoke(0x803fd0u, SCREENS, 11, a);
    }
}

static void label(int y1,int y2,const char *s,uint32_t font){label_at(120,445,46,y1,y2,s,font);}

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
    label(145, 205, "Avvia il preparatore da questo menu. Gli ZIP vengono elaborati esternamente.\n"
          "Solo i mancanti entrano nelle nuove partite. Le carriere salvate mantengono il proprio elenco.", 2);
    label(215, restart_required ? 390 : 405, status, 2);
    if (restart_required) label(392, 420, "Riavvia il gioco per usare i dati importati.", 2);
    const char *partial=strstr(history,"In parte - da correggere");
    if(partial){char complete[1800];size_t n=(size_t)(partial-history);if(n>=sizeof complete)n=sizeof complete-1;memcpy(complete,history,n);complete[n]=0;label_at(460,785,43,145,260,complete,2);label_at(460,785,43,275,420,partial,2);}
    else label_at(460,785,43,145,420,history,2);
    if (!worker) {
        uint32_t item = scratch + 1600;
        static const char *const labels[]={"Avvia preparatore","Pulisci e prepara","Controlla database","Impostazioni","Esporta database CSV","Re-importa CSV","CSV e guida errori","Riduci spazio"};
        static const uint32_t ids[]={CHOOSE_ID,PREPARE_ID,CHECK_ID,SETTINGS_ID,EXPORT_ID,CSV_ID,FOLDER_ID,COMPACT_ID};
        memset(g_mem + item, 0, 8*ITEM_SIZE);
        for(unsigned i=0;i<8;i++){
            uint32_t row=item+i*ITEM_SIZE;wr16(g_mem,row,0xffff);
            win_put_str(row+4,labels[i],0xc8);wr32(g_mem,row+0xcc,ids[i]);
        }
        invoke(0x5ed300u, 0, 11, (uint32_t[]){120, 425, 445, 540, 2, 2, 3, 4, item, 0, 0});
        invoke(0x5ed300u, 0, 11, (uint32_t[]){460, 425, 785, 540, 2, 2, 3, 4, item+4*ITEM_SIZE, 0, 0});
    }
    invoke(0x5edcc0u, 0, 2, (uint32_t[]){worker ? 0u : 1u, 0});
    rt_ret_cdecl(0);
}

static int import_worker(void *unused)
{
    (void)unused;
    if(operation==6){
        char program[1800];
        int result=(size_t)snprintf(program,sizeof program,"%s/add from downloaded database.exe",win_game_dir)<sizeof program
            ?host_run_player_preparer(program,prepare_dir):-1;
        import_ok=result==1;
        snprintf(worker_report,sizeof worker_report,result<0?"Impossibile avviare game/add from downloaded database.exe. Installa l'aggiornamento Windows.":result==2?"Preparazione annullata. Nessuna importazione avviata.":result==0?"Preparazione esterna non completata. Controlla il riepilogo nella finestra del preparatore.":"Preparatore chiuso. Dati elaborati aggiornati per le nuove partite; controlla il riepilogo delle importazioni.");
        SDL_AtomicSet(&completed,1);return 0;
    }
    if(operation==1){
        char cleaned[480],prepared[600],compact[600];
        player_import_compact(compact,sizeof compact); /* free disk before the new generation */
        import_ok=player_import_remove_existing(prepare_dir,cleaned,sizeof cleaned);
        if(import_ok){char policy[480];import_ok=player_import_prepare_catalog(policy,sizeof policy);if(!import_ok)snprintf(cleaned,sizeof cleaned,"%s",policy);}
        if(!import_ok){snprintf(worker_report,sizeof worker_report,"%.600s\n%.600s",cleaned,compact);SDL_AtomicSet(&completed,1);return 0;}
        import_ok=historical_intake_prebuild(prepare_dir,prepared,sizeof prepared);
        snprintf(worker_report,sizeof worker_report,"%.430s\n%.460s\n%.460s",cleaned,prepared,compact);
        SDL_AtomicSet(&completed,1);return 0;
    }
    if(operation==2){
        seasons_db_preflight(worker_report,sizeof worker_report);import_ok=1;
        SDL_AtomicSet(&completed,1);return 0;
    }
    if(operation==3){
        import_ok=player_import_export_csv(worker_report,sizeof worker_report);
        SDL_AtomicSet(&completed,1);return 0;
    }
    if(operation==5){
        import_ok=player_import_compact(worker_report,sizeof worker_report);
        SDL_AtomicSet(&completed,1);return 0;
    }
    if(operation==4){
        import_ok=player_import_csv(selected[0],worker_report,sizeof worker_report);
        host_free_paths(selected,selected_count);selected=NULL;selected_count=0;
        SDL_AtomicSet(&completed,1);return 0;
    }
    /* Import validates the chosen archives itself. Scanning every installed
     * database here is unrelated work and its recognized count was misleading.
     * Full preflight stays behind the explicit Controlla database command. */
    import_ok = player_import_archives((const char *const *)selected, selected_count, worker_report, sizeof worker_report);
    if(import_ok){char cleanup[600];if(player_import_remove_existing(prepare_dir,cleanup,sizeof cleanup)){size_t n=strlen(worker_report);snprintf(worker_report+n,sizeof worker_report-n,"\n%.580s",cleanup);}else{snprintf(worker_report,sizeof worker_report,"%s",cleanup);import_ok=0;}}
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
            if(operation!=5)restart_required = (operation==0||operation==4||operation==6) && import_ok && !historical_intake_reload();
            if (restart_required) {
                size_t n = strlen(status);
                if (n < sizeof status - 2)
                    snprintf(status + n, sizeof status - n, "\nRiavvia il gioco per usare i dati importati.");
            }
            if(operation!=5)player_import_history(history,sizeof history);
            fprintf(stderr, "recomp: manual player import: %s\n", status);
            rt_ret_cdecl(REBUILD);
        } else rt_ret_cdecl(0);
        return;
    }
    int clicked = (int16_t)rt_arg(0);
    uint32_t id = clicked >= 0 && clicked < 1200
                    ? rd16(g_mem, WIDGETS + (uint32_t)clicked * 0x18c + 8) : 0;
    if(id==CHOOSE_ID){
        if(season_game_on()){rt_ret_cdecl(REBUILD);return;}
        operation=6;restart_required=0;
        const char *dir=win_data_set_dir();
        if(dir&&*dir)snprintf(prepare_dir,sizeof prepare_dir,"%s",dir);
        else snprintf(prepare_dir,sizeof prepare_dir,"%s/Data",win_game_dir);
        snprintf(status,sizeof status,"Preparatore aperto in una finestra separata. Seleziona la cartella ZIP e attendi il riepilogo. Chiudi il preparatore per tornare a questo menu.");
        SDL_AtomicSet(&completed,0);worker=SDL_CreateThread(import_worker,"player-import",NULL);
        if(!worker)snprintf(status,sizeof status,"Impossibile avviare il preparatore: %s",SDL_GetError());
        rt_ret_cdecl(REBUILD);return;
    }
    if(id==SETTINGS_ID){options_screen_open(1);rt_ret_cdecl((uint32_t)-4);return;}
    if(id==FOLDER_ID){char dir[1600];if(!player_import_folder(dir,sizeof dir)||!host_open_folder(dir))snprintf(status,sizeof status,"Impossibile aprire la cartella CSV. Esporta prima il CSV.");rt_ret_cdecl(REBUILD);return;}
    if(id==PREPARE_ID || id==CHECK_ID || id==EXPORT_ID || id==COMPACT_ID){
        operation=id==COMPACT_ID?5:id==PREPARE_ID?1:id==CHECK_ID?2:3;if(operation!=5)restart_required=0;
        if(operation==1&&!historical_intake_reload()){
            restart_required=1;snprintf(status,sizeof status,"Riavvia il gioco prima della pulizia e preparazione.");rt_ret_cdecl(REBUILD);return;
        }
        const char *dir=win_data_set_dir();
        if(dir&&*dir)snprintf(prepare_dir,sizeof prepare_dir,"%s",dir);
        else snprintf(prepare_dir,sizeof prepare_dir,"%s/Data",win_game_dir);
        snprintf(status,sizeof status,operation==5?"Compressione dei file importati in corso. Catalogo e backup vengono conservati.":"Preparazione in corso: pulizia dei nati prima del 01-01-1980, database e riduzione spazio.");
        SDL_AtomicSet(&completed,0);worker=SDL_CreateThread(import_worker,"player-import",NULL);
        if(!worker)snprintf(status,sizeof status,"Impossibile avviare la preparazione: %s",SDL_GetError());
        rt_ret_cdecl(REBUILD);return;
    }
    if (id == CHOOSE_ID || id==CSV_ID) {
        operation=id==CSV_ID?4:0;
        {const char *dir=win_data_set_dir();if(dir&&*dir)snprintf(prepare_dir,sizeof prepare_dir,"%s",dir);else snprintf(prepare_dir,sizeof prepare_dir,"%s/Data",win_game_dir);}
        int picked = operation==4 ? host_pick_csv_file("Re-importa CSV", &selected, &selected_count) : host_pick_zip_files("Importa giocatori", &selected, &selected_count);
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
    if (!scratch) scratch = win_static_alloc(1600 + 8*ITEM_SIZE);
    if (!worker)
        snprintf(status, sizeof status, "I dati vengono conservati nel database locale.\n"
                 "Nelle partite i giocatori restano nascosti fino all'eta minima di 12 anni.\n"
                 "Avvia preparatore apre game/add from downloaded database.exe: i dati elaborati restano su disco.\n"
                 "Impostazioni e controlli sono disponibili qui prima della partita.");
    if(!worker)player_import_history(history,sizeof history);
    uint32_t a[] = {rt_host_fn("player_import_build", build), rt_host_fn("player_import_input", input), 0, 0, 0};
    invoke(0x7fe600u, SCREENS, 5, a);
}

