/* Lightweight external-preparer launcher. Never read catalogues on the UI
 * thread. Waiting for the child runs on a worker; original widgets stay on
 * the main thread. Keep career creation unavailable until preparation ends. */
#include "player_import_screen.h"
#include "player_import.h"
#include "season.h"
#include "cp1252.h"
#include "win.h"
#include "ui_strings.h"
#include "../host.h"
#include <SDL.h>

#define SCREENS 0xb74450u
#define TOP_NODE (SCREENS + 0x7d4u + 0x0eu)
#define WIDGETS (0xb77c94u + 0xba95eu)
#define ITEM_SIZE 0xd4u
#define CHOOSE_ID 0x7d41u
#define HEADING_RED 0xae31a8u
#define TEXT_LIGHT 0xae3184u
#define REBUILD 0xfffffff5u

static uint32_t scratch;
static char status[1400];
static int worker_result;
static SDL_Thread *worker;
static SDL_atomic_t completed;
static char prepare_dir[1400];
static int bundle_sync;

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
            snprintf(line, sizeof line, "%s", ui_text("See the game log for details.", "Altri dettagli nel log del gioco."));
        uint32_t a[] = {(uint32_t)left, (uint32_t)y, (uint32_t)right, (uint32_t)(y + 22), 1, 0, 1, font,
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
    invoke(0x803f80u, SCREENS, 2, (uint32_t[]){text(bundle_sync
        ? ui_text("Player database update", "Aggiornamento database giocatori")
        : ui_text("Import players", "Importa giocatori")), 0});
    label_at(120,785,90,145,215,bundle_sync
        ? ui_text("Installing the corrected catalog included in the update. The CSV does not need to be imported again.",
                  "Installazione del catalogo corretto incluso nell’aggiornamento. Non serve reimportare il CSV.")
        : ui_text("Use the external player preparer to import ZIP or CSV files, compact data and clean up records.",
                  "ZIP, correzioni CSV, compattazione e pulizia sono disponibili nel preparatore esterno."),2);
    label_at(120,785,90,225,405,status,2);
    if (!worker && !bundle_sync) {
        uint32_t item=scratch+1600;
        memset(g_mem+item,0,ITEM_SIZE);
        wr16(g_mem,item,0xffff);
        win_put_str(item+4,ui_text("Open player preparer", "Avvia preparatore"),0xc8);
        wr32(g_mem,item+0xcc,CHOOSE_ID);
        invoke(0x5ed300u,0,11,(uint32_t[]){120,425,445,480,2,2,3,1,item,0,0});
    }
    invoke(0x5edcc0u,0,2,(uint32_t[]){worker?0u:1u,0});
    rt_ret_cdecl(0);
}

static int import_worker(void *unused)
{
    (void)unused;
    char program[1800];
    worker_result=(size_t)snprintf(program,sizeof program,"%s/add from downloaded database.exe",win_game_dir)<sizeof program
        ?host_run_player_preparer(program,bundle_sync?NULL:prepare_dir):-1;
    /* Do not reload the multi-gigabyte audit catalogue when the child exits. */
    SDL_AtomicSet(&completed,1);
    return 0;
}

static const char *report(int result)
{
    if (bundle_sync) {
        if (result == 1) return ui_text(
            "Player database updated. Local edits and deletions were preserved. Select Back to continue.",
            "Database giocatori aggiornato. Correzioni ed eliminazioni locali conservate. Puoi proseguire con Indietro.");
        return ui_text(
            "Update failed. Previous data was preserved. See bundle-update.log in the user data folder.",
            "Aggiornamento database non completato. Dati precedenti conservati. Consulta bundle-update.log nella cartella dati utente.");
    }
    if (result < 0) return ui_text(
        "Could not open the player preparer. Install the Windows update.",
        "Impossibile avviare il preparatore esterno. Installa l'aggiornamento Windows.");
    if (result == 2) return ui_text("Preparation cancelled.", "Preparazione annullata.");
    if (result == 0) return ui_text(
        "Preparation did not finish. Check the report in the external window.",
        "Preparazione non completata. Consulta il riepilogo nella finestra esterna.");
    return ui_text(
        "Player preparer closed. Check its report and restart the game before starting a new career with the updated data.",
        "Preparatore chiuso. Consulta il suo riepilogo. Riavvia il gioco prima di creare una nuova carriera con i dati aggiornati.");
}

static void start_preparer(void)
{
    const char *dir=win_data_set_dir();
    if(dir&&*dir)snprintf(prepare_dir,sizeof prepare_dir,"%s",dir);
    else snprintf(prepare_dir,sizeof prepare_dir,"%s/Data",win_game_dir);
    const char *progress = bundle_sync
        ? ui_text("Updating the bundled player database. Local edits and saved games will be preserved.",
                  "Aggiornamento del database giocatori incluso nell’installer. Attendi: le correzioni locali e i salvataggi vengono conservati.")
        : ui_text("The player preparer is open in a separate window. Close it after reviewing the report to return to the game.",
                  "Preparatore aperto in una finestra separata. Chiudilo dopo il riepilogo per tornare al gioco.");
    snprintf(status,sizeof status,"%s",progress);
    SDL_AtomicSet(&completed,0);
    worker=SDL_CreateThread(import_worker,"player-preparer",NULL);
    if(!worker)snprintf(status,sizeof status,ui_text("Could not start the player preparer: %s", "Impossibile avviare il preparatore: %s"),SDL_GetError());
}

static void input(void)
{
    if(worker){
        if(SDL_AtomicGet(&completed)){
            SDL_WaitThread(worker,NULL);worker=NULL;
            snprintf(status,sizeof status,"%s",report(worker_result));
            fprintf(stderr,"recomp: external player launcher: %s\n",status);
            rt_ret_cdecl(REBUILD);
        }else rt_ret_cdecl(0);
        return;
    }
    int clicked=(int16_t)rt_arg(0);
    uint32_t id=clicked>=0&&clicked<1200?rd16(g_mem,WIDGETS+(uint32_t)clicked*0x18c+8):0;
    if(id==CHOOSE_ID){start_preparer();rt_ret_cdecl(REBUILD);return;}
    uint32_t a=rt_arg(0),r=invoke(0x7615d0u,0,1,&a);
    if(!r)r=invoke(0x7643d0u,0,1,&a);
    rt_ret_cdecl(r);
}

static void open_screen(void)
{
    if(season_game_on())return;
    if(!scratch)scratch=win_static_alloc(1600+ITEM_SIZE);
    if(!worker)start_preparer();
    uint32_t a[]={rt_host_fn("player_import_build",build),rt_host_fn("player_import_input",input),0,0,0};
    invoke(0x7fe600u,SCREENS,5,a);
}

void player_import_screen_open(void){if(worker)return;bundle_sync=0;open_screen();}
int player_import_screen_sync_if_needed(void)
{
 static int checked;if(checked||season_game_on())return 0;checked=1;
 if(!player_import_bundle_pending())return 0;
 bundle_sync=1;open_screen();return 1;
}
