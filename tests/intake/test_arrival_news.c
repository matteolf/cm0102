#include "win.h"
#include "intake_arrival_news.h"
#include "club_teams.h"
#include <assert.h>
#include <stdlib.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
enum {BASE=0x10000,CLUB=0x20000,STORE=0x30000,TEXT=0x35000,SAVED=0x60000};
static uint32_t allocation=0x40000;static unsigned delivered,linked;static char rendered[1024];
uint32_t win_static_alloc(uint32_t n){uint32_t out=allocation;allocation+=(n+15)&~15u;return out;}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *a)
{
 if(fn==0x53dba0){assert(n==4&&a[0]==BASE);snprintf(win_str(a[1]),a[2],"Lino Marzorati");}
 else if(fn==0x77bbe0){assert(n==2);memset(g_mem+cpu.ecx,0,0x100);wr32(g_mem,cpu.ecx,a[0]);}
 else if(fn==0x785790){assert(n==2&&a[0]<50);wr32(g_mem,cpu.ecx+5+4*a[0],a[1]);}
 else if(fn==0x785d40){assert(cpu.ecx==STORE&&n==3&&a[1]==BASE+19*110);memcpy(g_mem+SAVED,g_mem+a[0],0xdf);delivered++;}
 else if(fn==0x4afa40){assert(cpu.ecx==TEXT&&!n);rendered[0]=0;}
 else if(fn==0x4ae770){assert(cpu.ecx==TEXT&&n==1);snprintf(rendered,sizeof rendered,"%s",win_str(a[0]));}
 else if(fn==0x4ae8a0){assert(cpu.ecx==TEXT&&n==3&&a[1]==0x7d7&&a[2]==BASE&&!strcmp(win_str(a[0]),"Lino Marzorati"));linked++;}
 else assert(0);return 1;
}
int main(void)
{
 g_mem=calloc(1,0xc00000);assert(g_mem);wr32(g_mem,0xae23bc,BASE);wr32(g_mem,0xae2364,20);wr32(g_mem,0xb7431c,STORE);wr32(g_mem,0x9eb2dc,4);
 wr32(g_mem,BASE+19*110,19);wr32(g_mem,CLUB+0xcf,BASE+19*110);wr32(g_mem,BASE+0x39,CLUB);wr32(g_mem,BASE+16,0x12345678);
 intake_arrival_news(BASE,CLUB,CLUB_U14,12,1);assert(delivered==1&&intake_arrival_item(SAVED));
 assert(intake_arrival_text(SAVED,TEXT,1)&&linked==1&&strstr(rendered,"Lino Marzorati")&&strstr(rendered,"Under 14")&&strstr(rendered,"12 anni"));
 uint8_t native_saved_item[0xdf];memcpy(native_saved_item,g_mem+SAVED,sizeof native_saved_item);memset(g_mem+SAVED,0,sizeof native_saved_item);memcpy(g_mem+SAVED,native_saved_item,sizeof native_saved_item);
 assert(intake_arrival_text(SAVED,TEXT,0)&&strstr(rendered,"Nuovo arrivo:")&&linked==2);
 intake_arrival_news(BASE,CLUB,CLUB_FIRST,29,0);assert(delivered==2);assert(intake_arrival_text(SAVED,TEXT,1)&&strstr(rendered,"Prima Squadra")&&strstr(rendered,"29 anni")&&!strstr(rendered,"compiuto 12"));
 wr32(g_mem,BASE+16,0x99887766);unsigned before=linked;assert(intake_arrival_text(SAVED,TEXT,1)&&linked==before&&strstr(rendered,"Lino Marzorati"));
 wr32(g_mem,CLUB+0xcf,BASE);intake_arrival_news(BASE,CLUB,CLUB_U14,12,1);assert(delivered==2); /* AI club */
 wr32(g_mem,CLUB+0xcf,BASE+19*110);wr32(g_mem,BASE+0x39,0);intake_arrival_news(BASE,CLUB,CLUB_U14,12,1);assert(delivered==2); /* Failed placement */
 free(g_mem);puts("PASS native intake news, human-club delivery, actual squad/age, clickable name, native item roundtrip and reused-identity guard");return 0;
}
