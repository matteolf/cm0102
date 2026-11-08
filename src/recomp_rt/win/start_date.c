/* Select the original run-up target BEFORE player initialization and the
 * January-to-start simulation. Never rewind an already initialized world. */
#include "win.h"
#include "options.h"
#include "season.h"
#include "season_change.h"
#include "start_date.h"
#include <stdio.h>
#include <string.h>
static int leap(int y){return y%4==0&&(y%100!=0||y%400==0);}
int start_date_days(int year,int month)
{
    static const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    return month>=1&&month<=12?days[month-1]+(month==2&&leap(year)):0;
}
int start_date_valid(int season,const StartDate *d)
{
    return season>=SEASON_FIRST_YEAR&&season<=SEASON_JUMP_LAST&&d &&
        (d->year==season || (d->year==season+1&&d->month<=6)) &&
        d->day>=1&&d->day<=start_date_days(d->year,d->month);
}
int start_date_read(int season,StartDate *d)
{
    const char *s=options_string(OPT_START_DATE);int next=0;
    if(!s || !strcmp(s,"auto"))return 0;
    if(!strncmp(s,"next:",5)){next=1;s+=5;}
    /* Fixed-width preference is relative to the season, not to today's year. */
    if(strlen(s)!=5||s[2]!='-'||s[0]<'0'||s[0]>'9'||s[1]<'0'||s[1]>'9'||
       s[3]<'0'||s[3]>'9'||s[4]<'0'||s[4]>'9')return 0;
    *d=(StartDate){season+next,(s[0]-'0')*10+s[1]-'0',(s[3]-'0')*10+s[4]-'0'};
    return start_date_valid(season,d);
}
int start_date_save(int season,const StartDate *d)
{
    if(!start_date_valid(season,d))return 0;
    char value[20];snprintf(value,sizeof value,"%s%02d-%02d",d->year>season?"next:":"",d->month,d->day);
    return options_set(OPT_START_DATE,value);
}
void start_date_text(int season,char *text,size_t room)
{
    StartDate d;
    if(start_date_read(season,&d))snprintf(text,room,"Start: %02d/%02d/%04d",d.day,d.month,d.year);
    else snprintf(text,room,"Start: automatic (league)");
}
void o_00830520(void);
RT_WRAP(00830520, selected_new_game_date)
{
    o_00830520();
    if(!rt_unwinding&&season_change_is_creating())
        fprintf(stderr,"recomp: original league start target before four-week adjustment: day=%u year=%u\n",
                rd16(g_mem,0xdd6ec8u),rd16(g_mem,0xdd6ecau));
}
/* create_game subtracts four weeks at 0x828485 and copies the result back at
 * 0x828495. Apply only AFTER that copy (checked instruction 0x82849a), while
 * initialization has not begun. copy is the assignment's original Date result. */
void rt_start_date_apply(uint32_t copy)
{
    if(rt_unwinding||season_game_on()||!season_change_is_creating())return;
    StartDate d;int season=season_start_year();
    if(!start_date_read(season,&d))return;
    Cpu saved=cpu;
    uint32_t args[]={(uint32_t)d.day,(uint32_t)d.month-1,(uint32_t)d.year,UINT32_MAX};
    cpu.ecx=0xdd6ec8u;
    rt_callback(0x54a130u,4,args);
    if(!rt_unwinding){
        if(copy && copy<=UINT32_MAX-8u)memcpy(g_mem+copy,g_mem+0xdd6ec8u,8);
        cpu=saved;
        fprintf(stderr,"recomp: chosen new-game start date: %02d/%02d/%04d (season %d/%02d); original run-up retained\n",
                d.day,d.month,d.year,season,(season+1)%100);
    }
}
