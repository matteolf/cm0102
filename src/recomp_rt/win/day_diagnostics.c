/* Observability only: delegate every original operation without skipping work,
 * changing dates, consuming RNG, or altering the original CPU/stack result. */
#include "win.h"
#include "../host.h"
static uint64_t now(void)
{
#ifdef GOLD_DIAGNOSTIC_LOG
 return gold_log_time_us();
#else
 return host_unix_time_us();
#endif
}
static uint64_t begin(const char *section)
{
 int year=rd16(g_mem,0xae2c92u),day=(int16_t)rd16(g_mem,0xae2c90u)+1,month=1;
 static const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
 while(month<12){int n=days[month-1]+(month==2&&year%4==0&&(year%100!=0||year%400==0));if(day<=n)break;day-=n;month++;}
 fprintf(stderr,"recomp: day %02d/%02d/%04d BEGIN %s\n",day,month,year,section);return now();
}
static void end(const char *section,uint64_t start)
{uint64_t t=now();fprintf(stderr,"recomp: day %s %s: %.3f seconds\n",rt_unwinding?"INTERRUPTED":"END",section,t>=start?(double)(t-start)/1000000.0:0.0);}
void o_005ce060(void);
RT_WRAP(005ce060, diagnostic_daily_competitions)
{uint64_t t=begin("original competitions");o_005ce060();end("original competitions",t);}
void o_005ce2d0(void);
RT_WRAP(005ce2d0, diagnostic_daily_staff)
{uint64_t t=begin("original staff update");o_005ce2d0();end("original staff update",t);}
void o_004c7ac0(void);
RT_WRAP(004c7ac0, diagnostic_daily_contracts)
{uint64_t t=begin("original contracts");o_004c7ac0();end("original contracts",t);}
/* The original PE names this fixed store "club cup history.tmp" (0x98b62c).
 * Some runs replace its terminator with one control byte. Windows cannot open
 * that name. Restore only this exact internal basename with ONE trailing
 * control byte; valid suffixes, other files and general I/O failures stay intact.
 * Repair the original buffer so subsequent reads/save-part names agree too. */
static int repair_history_name(uint32_t path)
{
 static const char expected[]="club cup history.tmp";
 if(path<0x10000u||path>UINT32_MAX-1024u)return 0;
 char *name=win_str(path);size_t n=0;while(n<1024&&name[n])n++;
 if(n==1024)return 0;
 size_t base=n;while(base&&name[base-1]!='/'&&name[base-1]!='\\')base--;
 size_t len=sizeof expected-1;
 if(n-base!=len+1||memcmp(name+base,expected,len))return 0;
 unsigned bad=(unsigned char)name[base+len];if(!bad||bad>=32)return 0;
 name[base+len]=0;
 fprintf(stderr,"recomp: repaired internal history filename terminator: path=\"%s\" removed=0x%02x address=%08x\n",name,bad,path+(uint32_t)base+(uint32_t)len);
 return 1;
}
void o_00945b00(void);
RT_WRAP(00945b00, diagnostic_original_fopen)
{
 uint32_t path=rt_arg(0),mode=rt_arg(1);Cpu input=cpu;o_00945b00();
 /* Leave any successfully opened file unchanged (including POSIX files with
  * control bytes). On failure, recover this one known malformed name and
  * retry ONCE. All other failures retain the original result. */
 if(!rt_unwinding&&!cpu.eax&&repair_history_name(path)){cpu=input;o_00945b00();}
 if(!rt_unwinding&&!cpu.eax&&mode){const char *m=win_str(mode);
  if(strchr(m,'a')||strchr(m,'w')||strchr(m,'+'))fprintf(stderr,"recomp: FILE OPEN FAILED: original path=\"%s\" mode=\"%s\"\n",path?win_str(path):"(null)",m);
 }
}
