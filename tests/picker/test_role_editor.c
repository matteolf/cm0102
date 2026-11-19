#ifdef NDEBUG
#undef NDEBUG
#endif
#include "win.h"
#include "role_editor.h"
#include <assert.h>
#include <stdlib.h>
Cpu cpu;uint8_t *g_mem;int rt_unwinding;
static int forwarded;
void o_005b7d20(void){forwarded++;rt_ret_cdecl(0x214);}
void o_006e2f20(void){forwarded++;rt_ret_cdecl(100);}
void o_0053ee50(void){forwarded++;snprintf(win_str(rt_arg(1)),rt_arg(2),"native");rt_ret_cdecl(42);}
void f_005b7d20(void);void f_006e2f20(void);void f_0053ee50(void);
#define S 0x20000u
#define D 0x30000u
static void frame(void){cpu=(Cpu){.esp=0x10000};wr32(g_mem,cpu.esp,RT_RETURN_ADDR);}
static void player(void){wr32(g_mem,0xae2364,1);wr32(g_mem,0xae23bc,S);wr32(g_mem,S,0);wr32(g_mem,S+0x61,D);wr32(g_mem,S+0x10,19800101);memset(g_mem+D,0,70);wr8(g_mem,D+0x11,20);wr8(g_mem,D+0x13,20);wr8(g_mem,D+0x17,20);wr8(g_mem,D+0x18,20);wr8(g_mem,D+0x19,20);}
int main(void)
{
 g_mem=calloc(1,0xc00000);assert(g_mem);player();
 /* Independent axes and a single pair: D(R) must not erase M(R). */
 assert(role_editor_remove(S,2,4));assert(!role_editor_allowed(S,2,4));assert(role_editor_allowed(S,4,4));assert(role_editor_allowed(S,2,2));
 assert(!role_editor_accepts(S,2,0x804)&&role_editor_accepts(S,4,0x810));
 frame();wr32(g_mem,cpu.esp+4,S);wr32(g_mem,cpu.esp+8,D);wr32(g_mem,cpu.esp+16,0x804);f_006e2f20();assert((int32_t)cpu.eax==-10000&&!forwarded);
 frame();wr32(g_mem,cpu.esp+4,S);wr32(g_mem,cpu.esp+8,D);wr32(g_mem,cpu.esp+16,0x810);f_006e2f20();assert(cpu.eax==100&&forwarded==1);
 frame();wr32(g_mem,cpu.esp+4,D);wr32(g_mem,cpu.esp+8,0x40000);wr32(g_mem,cpu.esp+12,240);f_0053ee50();assert(cpu.eax==42&&strstr(win_str(0x40000),"MD")&&!strstr(win_str(0x40000),"/DD")&&!strstr(win_str(0x40000),"DC-S"));
 assert(role_editor_remove(S,2,5));assert(!role_editor_accepts(S,2,0x104)&&role_editor_accepts(S,4,0x110));
 frame();wr32(g_mem,cpu.esp+4,D);f_005b7d20();assert(!(cpu.eax&4)&&(cpu.eax&0x10));
 assert(role_editor_remove(S,8,4));assert(!role_editor_accepts(S,4,0x810)&&role_editor_accepts(S,4,0x110));
 uint32_t n=role_editor_tail_size(),base;uint8_t *buf=malloc(n+7);memset(buf,0x51,7);role_editor_tail_write(buf+7);role_editor_reset();assert(role_editor_tail_split(buf,n+7,&base)&&base==7);assert(role_editor_tail_read(buf,n+7,base));assert(!role_editor_accepts(S,2,0x104)&&!role_editor_accepts(S,4,0x810));
 /* Checksum error is rejected; current state stays intact. */
 buf[20]^=1;assert(!role_editor_tail_split(buf,n+7,&base));assert(role_editor_changed(S));free(buf);
 /* A recycled ID with a different birth date never adopts the exclusions. */
 wr32(g_mem,S+0x10,19810101);assert(!role_editor_changed(S)&&role_editor_accepts(S,2,0x804));wr32(g_mem,S+0x10,19800101);
 assert(role_editor_restore(S)&&!role_editor_tail_size());assert(role_editor_accepts(S,2,0x804));
 /* Last valid role/lane cannot be removed; all removals are atomic. */
 memset(g_mem+D,0,70);wr8(g_mem,D+0xf,20);assert(!role_editor_remove(S,0,5)&&!role_editor_changed(S));
 assert(!role_editor_remove(S,9,0)&&!role_editor_remove(S,8,5));
 /* Old saves, no extension: no constraints leak from a previous career. */
 player();assert(role_editor_remove(S,2,5));assert(role_editor_tail_read(NULL,0,0)&&!role_editor_changed(S));
 role_editor_reset();free(g_mem);puts("Role editor: independent roles/sides, exact pairs, native scorer/text, last-position guard, restore, checked save and identity isolation passed");
}
