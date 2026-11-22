/* Observability only: delegate every original operation without skipping work,
 * changing dates, consuming RNG, or altering the original CPU/stack result. */
#include "win.h"
#include "../host.h"
#include "historical_capacity.h"
#include "file_list_paths.h"
#include "historical_attributes.h"
#include "historical_intake.h"
#include "database_integrity.h"
static uint64_t now(void)
{
#ifdef GOLD_DIAGNOSTIC_LOG
 return gold_log_time_us();
#else
 return host_unix_time_us();
#endif
}
static void audit(const char *when,const char *section)
{char stage[128];snprintf(stage,sizeof stage,"%s %s",when,section);rt_attribute_audit(stage);}
static uint64_t begin(const char *section)
{
 historical_intake_processing(1);
 file_list_paths_check(section);
 audit("before",section);
 int year=rd16(g_mem,0xae2c92u),day=(int16_t)rd16(g_mem,0xae2c90u)+1,month=1;
 static const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
 while(month<12){int n=days[month-1]+(month==2&&year%4==0&&(year%100!=0||year%400==0));if(day<=n)break;day-=n;month++;}
 fprintf(stderr,"recomp: day %02d/%02d/%04d BEGIN %s\n",day,month,year,section);return now();
}
static void end(const char *section,uint64_t start)
{if(!rt_unwinding)audit("after",section);uint64_t t=now();fprintf(stderr,"recomp: day %s %s: %.3f seconds\n",rt_unwinding?"INTERRUPTED":"END",section,t>=start?(double)(t-start)/1000000.0:0.0);historical_intake_processing(0);}
void o_005ce060(void);
RT_WRAP(005ce060, diagnostic_daily_competitions)
{uint64_t t=begin("original competitions");o_005ce060();end("original competitions",t);}
void o_005ce2d0(void);
RT_WRAP(005ce2d0, diagnostic_daily_staff)
{uint64_t t=begin("original staff update");historical_ability_pool_prepare();o_005ce2d0();end("original staff update",t);}
void o_004c7ac0(void);
RT_WRAP(004c7ac0, diagnostic_daily_contracts)
{uint64_t t=begin("original contracts");database_integrity_loaded();historical_intake_day();o_004c7ac0();end("original contracts",t);}
void o_00945b00(void);
RT_WRAP(00945b00, diagnostic_original_fopen)
{
 uint32_t path=rt_arg(0),mode=rt_arg(1),caller=rd32(g_mem,cpu.esp);file_list_paths_prepare_open(path,caller);o_00945b00();
 if(!rt_unwinding&&!cpu.eax&&mode){const char *m=win_str(mode);
  if(strchr(m,'a')||strchr(m,'w')||strchr(m,'+')){fprintf(stderr,"recomp: FILE OPEN FAILED: original path=\"%s\" mode=\"%s\"\n",path?win_str(path):"(null)",m);
   fprintf(stderr,"recomp: FILE OPEN origin: caller=%08x path_at=%08x",caller,path);
   if(path && !strncmp(win_str(path),"club cup history.tmp",20))fprintf(stderr," history_name_terminator=%02x",g_mem[path+20]);
   fprintf(stderr,"\n");
  }
 }
}

/* Day 250 (8 September 2001) runs the periodic retirement scan. Prune stale
 * dummy entries before either processing or extending a loaded queue. */
static void prune(uint32_t manager)
{
 uint32_t n=historical_retirements_prune(manager);
 if(n)fprintf(stderr,"recomp: retirements: removed %u unused historical slots from the queue\n",n);
}
void o_007a5790(void);
RT_WRAP(007a5790, diagnostic_retirement_scan)
{uint32_t manager=cpu.ecx;uint64_t t=begin("original retirement scan");prune(manager);historical_retirement_index_begin(manager);o_007a5790();historical_retirement_index_end();end("original retirement scan",t);}
void o_007a59e0(void);
RT_WRAP(007a59e0, diagnostic_retirement_process)
{uint32_t manager=cpu.ecx;uint64_t t=begin("original retirement processing");prune(manager);o_007a59e0();end("original retirement processing",t);}
void o_0076b100(void);
RT_WRAP(0076b100, diagnostic_daily_national_teams)
{uint64_t t=begin("original national teams");o_0076b100();end("original national teams",t);}
void o_0059b9c0(void);
RT_WRAP(0059b9c0, diagnostic_daily_finances)
{uint64_t t=begin("original finances");o_0059b9c0();end("original finances",t);}
