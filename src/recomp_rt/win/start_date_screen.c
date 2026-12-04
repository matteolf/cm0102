/* Original widgets and screen stack. Changes remain a draft until Apply. */
#include "win.h"
#include "ui_strings.h"
#include "season.h"
#include "options.h"
#include "start_date.h"
#include "season_screen.h"
#include "seasons_db.h"
#define SCREENS 0xb74450u
#define TOP_NODE (SCREENS+0x7d4u+0x0eu)
#define WIDGETS (0xb77c94u+0xba95eu)
#define FIRST_ID 0x7da0u
#define APPLY (FIRST_ID+6)
#define AUTOMATIC (FIRST_ID+7)
#define CANCEL (FIRST_ID+8)
#define REBUILD 0xfffffff5u
static uint32_t scratch;
static int selected_season,confirm_mode,confirmed;
static StartDate draft;
static char error[100];
static uint32_t invoke(uint32_t fn,uint32_t self,int n,const uint32_t *args)
{
    Cpu saved=cpu;cpu.ecx=self;uint32_t r=rt_callback(fn,n,args);
    if(!rt_unwinding)cpu=saved;return r;
}
static uint32_t text(const char *s){win_put_str(scratch,s,600);return scratch;}
static void label(int y,const char *s,unsigned font)
{
    uint32_t a[]={120,(uint32_t)y,770,(uint32_t)y+25,1,0,1,font,rd16(g_mem,0xae3184u),text(s),0};
    invoke(0x803fd0u,SCREENS,11,a);
}
static void build(void)
{
    uint32_t node=rd32(g_mem,TOP_NODE),prev=node?rd32(g_mem,node+0x1f4):0;
    char picture[260]="",line[140];if(prev)snprintf(picture,sizeof picture,"%.259s",win_str(prev+0x1fc));
    invoke(0x41c0d0u,0,1,(uint32_t[]){text(picture)});
    invoke(0x803f30u,SCREENS,3,(uint32_t[]){rd16(g_mem,0xae31a8u),rd16(g_mem,0xae3184u),text("Championship Manager: Gold Edition")});
    invoke(0x75db00u,0,2,(uint32_t[]){4,0});
    invoke(0x803f80u,SCREENS,2,(uint32_t[]){text(ui_text("New game start date", "Data iniziale della nuova partita")),0});
    snprintf(line,sizeof line,ui_text("Selected date: %02d/%02d/%04d", "Data scelta: %02d/%02d/%04d"),draft.day,draft.month,draft.year);
    label(155,line,3);
    label(195,draft.year<1965?ui_text("Before 1965: documented people and player arrivals, with partial squads.", "Prima del 1965: persone documentate, nuovi giocatori e rose parziali."):draft.year<2001?ui_text("Historical squads and staff with Gold league formats.", "Rose e staff storici con i formati dei campionati Gold."):draft.year<=SEASONS_LAST_REAL_START?ui_text("Period databases and real dates of birth.", "Database dell\x92""epoca e date di nascita reali."):ui_text("Earlier database with projected ages and seasons.", "Database precedente con et\xe0 e stagioni proiettate."),2);
    label(225,ui_text("Choose a day, month and year. Applies to new games only.", "Scegli giorno, mese e anno. La data vale solo per nuove partite."),1);
    if(error[0])label(255,error,1);
    else{snprintf(line,sizeof line,ui_text("Available dates: 01/01/%d - 31/12/%d.", "Periodo disponibile: 01/01/%d - 31/12/%d."),START_DATE_YEAR_FIRST,season_last_start_year());label(255,line,1);}
    uint32_t items=scratch+600;
    const char *const names[]={ui_text("Day -", "Giorno -"),ui_text("Day +", "Giorno +"),ui_text("Month -", "Mese -"),ui_text("Month +", "Mese +"),ui_text("Year -", "Anno -"), ui_text("Year +", "Anno +"),ui_text("Use selected date", "Usa data scelta"),ui_text("Automatic date", "Data automatica"),ui_text("Cancel", "Annulla"),ui_text("Year -10", "Anno -10"),ui_text("Year +10", "Anno +10")};
    memset(g_mem+items,0,11*0xd4);
    for(unsigned i=0;i<11;i++){
        uint32_t row=items+i*0xd4;wr16(g_mem,row,0xffff);win_put_str(row+4,names[i],0xc8);wr32(g_mem,row+0xcc,FIRST_ID+i);
    }
    invoke(0x5ed300u,0,11,(uint32_t[]){140,290,750,425,2,3,3,6,items,0,0});
    invoke(0x5ed300u,0,11,(uint32_t[]){140,430,750,455,2,1,2,2,items+9*0xd4,0,0});
    invoke(0x5ed300u,0,11,(uint32_t[]){120,465,770,515,3,1,2,3,items+6*0xd4,0,0});
    invoke(0x5edcc0u,0,2,(uint32_t[]){1,0});rt_ret_cdecl(0);
}
static void input(void)
{
    int clicked=(int16_t)rt_arg(0);
    uint32_t id=clicked>=0&&clicked<1200?rd16(g_mem,WIDGETS+(uint32_t)clicked*0x18c+8):0;
    if(id==FIRST_ID+9||id==FIRST_ID+10){
        draft.year+=id==FIRST_ID+9?-10:10;
        if(draft.year<START_DATE_YEAR_FIRST)draft.year=START_DATE_YEAR_FIRST;
        if(draft.year>season_last_start_year())draft.year=season_last_start_year();
        int n=start_date_days(draft.year,draft.month);if(draft.day>n)draft.day=n;
        error[0]=0;rt_ret_cdecl(REBUILD);return;
    }
    if(id>=FIRST_ID&&id<FIRST_ID+6){
        unsigned field=(id-FIRST_ID)/2;int step=(id-FIRST_ID)%2?1:-1;
        if(field==0){int n=start_date_days(draft.year,draft.month);draft.day=(draft.day-1+step+n)%n+1;}
        else if(field==1){int n=12;draft.month=(draft.month-1+step+n)%n+1;}
        else if(field==2){
            int year=draft.year+step;
            if(year>=START_DATE_YEAR_FIRST&&year<=season_last_start_year())draft.year=year;
        }
        int n=start_date_days(draft.year,draft.month);if(draft.day>n)draft.day=n;
        error[0]=0;rt_ret_cdecl(REBUILD);return;
    }
    if(id==APPLY||id==AUTOMATIC){
        if(!season_screen_prepare_year(draft.year,error,sizeof error)){rt_ret_cdecl(REBUILD);return;}
        int ok=id==APPLY?start_date_save(draft.year,&draft):start_date_save_auto(draft.year);
        if(ok&&!season_set_new_game(draft.year,-1)){snprintf(error,sizeof error,"%s",ui_text("Year unavailable.", "Anno non disponibile."));rt_ret_cdecl(REBUILD);return;}
        if(ok){if(confirm_mode)confirmed=1;confirm_mode=0;rt_ret_cdecl(0xfffffffeu);return;}
        snprintf(error,sizeof error,"%s",ui_text("Invalid date: check the day, month and year.", "Data non valida: controlla giorno, mese e anno."));rt_ret_cdecl(REBUILD);return;
    }
    if(id==CANCEL){confirm_mode=confirmed=0;rt_ret_cdecl(0xfffffffeu);return;}
    uint32_t arg=rt_arg(0),r=invoke(0x7615d0u,0,1,&arg);
    if(!r)r=invoke(0x7643d0u,0,1,&arg);rt_ret_cdecl(r);
}
void start_date_screen_open(int season)
{
    if(season_game_on()||season<START_DATE_YEAR_FIRST||season>season_last_start_year())return;
    if(!scratch)scratch=win_static_alloc(600+11*0xd4);
    selected_season=season;error[0]=0;confirm_mode=confirmed=0;
    if(!start_date_read(season,&draft)){
        draft=(StartDate){season,5,1};
        if(!strncmp(options_string(OPT_START_DATE),"next:",5))
            snprintf(error,sizeof error,"%s",ui_text("Choose a date in the starting year of the season.", "Scegli una data nell\x92""anno di inizio della stagione."));
    }
    invoke(0x7fe600u,SCREENS,5,(uint32_t[]){rt_host_fn("start_date_build",build),rt_host_fn("start_date_input",input),0,0,0});
}

void start_date_screen_confirm(int season)
{
    start_date_screen_open(season);if(!rt_unwinding)confirm_mode=1;
}
int start_date_take_confirmation(void)
{
    int result=confirmed;confirmed=0;return result;
}
