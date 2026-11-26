#include "win.h"
#include "options.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
Cpu cpu; uint8_t *g_mem; int rt_unwinding;
const uint32_t rt_site_speed_copy=0x719c4e,rt_site_speed_very_fast=0x719866;
void rt_commentary_choose(uint32_t);void f_005fcff0(void);void starter_fixture_subs(uint32_t);
static unsigned native_speed=125;
void o_005fd100(void){native_speed=rt_arg(0);rt_ret_stdcall(0,2);}
void o_005fcff0(void){rt_ret_stdcall(native_speed,1);}
void f_006b55c0(void);void f_006d7b00(void);
uint32_t rt_commentary_speed(uint32_t);
static unsigned expected_speed,steps,lines;
void win_game_work(void) {}
void o_006d7b00(void)
{
    assert(g_mem[cpu.ecx+0x2db0]==expected_speed);
    lines++;rt_ret_stdcall(0x2468,8);
}
void o_006b55c0(void)
{
    uint32_t human=rt_arg(0);
    if(human){
        uint32_t context=rd32(g_mem,human+0x57),active=rd32(g_mem,context+0x8f7a);
        assert(g_mem[active+0x2db0]==expected_speed);
        Cpu before=cpu;cpu.ecx=active;f_006d7b00();cpu=before;
        /* Fastest must stay 10 even inside a nested line and after returning. */
        assert(g_mem[active+0x2db0]==expected_speed);
    }
    steps++;rt_ret_stdcall(0x1234,1);
}
static void active_step(uint32_t human)
{
    cpu=(Cpu){.esp=0x2000,.ecx=0x70000};wr32(g_mem,cpu.esp,0);wr32(g_mem,cpu.esp+4,human);
    f_006b55c0();assert(cpu.esp==0x2008&&cpu.eax==0x1234);
}
#ifdef TEST_COMMENTARY_HOOKS
unsigned hook_zf;
void speed_delay_hook(void);void speed_ctor_hook(void);void speed_copy_hook(void);void speed_pause_hook(void);void speed_choice_hook(void);
static void hooks(unsigned speed)
{
    const uint32_t match=0x60000;
    cpu=(Cpu){.esp=0x2000,.ecx=match,.esi=match,.eax=0x1234007d,.ebx=13,.edx=17,.edi=19,.ebp=23};
    Cpu before=cpu;g_mem[match+0x2db0]=150;speed_ctor_hook();
    assert(g_mem[match+0x2db0]==speed && !memcmp(&cpu,&before,sizeof(Cpu)));
    g_mem[match+0x2db0]=150;speed_copy_hook();
    assert(g_mem[match+0x2db0]==speed && !memcmp(&cpu,&before,sizeof(Cpu)));
    for(unsigned value=0;value<256;value++){
        cpu=before;g_mem[match+0x2db0]=(uint8_t)value;speed_pause_hook();
        assert(hook_zf==(speed==10||speed==20));
        assert(!memcmp(&cpu,&before,sizeof(Cpu)) && g_mem[match+0x2db0]==value);
    }
    cpu=before;cpu.eax=0x98760000u|speed;before=cpu;speed_choice_hook();
    assert(g_mem[match+0x2db0]==speed && !memcmp(&cpu,&before,sizeof(Cpu)));
}
#endif
static void set(unsigned caller,unsigned speed){cpu.esp=0x2000;wr32(g_mem,cpu.esp,caller);wr32(g_mem,cpu.esp+4,speed);wr32(g_mem,cpu.esp+8,0);if(caller==0x71a422)rt_commentary_choose(speed);o_005fd100();}
static unsigned get(unsigned manager){cpu.esp=0x2000;wr32(g_mem,cpu.esp,0);wr32(g_mem,cpu.esp+4,manager);f_005fcff0();return cpu.eax&0xffff;}
int main(void){
 char dir[]="/tmp/cm-match-XXXXXX",path[256];assert(mkdtemp(dir));snprintf(path,sizeof path,"%s/settings.txt",dir);options_load(path);
 g_mem=calloc(1,0xc00000);assert(g_mem);
 assert(get(0)==125);set(0x71a422,10);assert(get(0)==10);
 /* Automatic setup, halftime rebuild and next match must not overwrite choice. */
 set(0x6b4772,125);assert(get(0)==10);assert(get(0x10000)==125);
 options_load(path);assert(get(0)==10);set(0x71a422,55);assert(get(0)==55);
 set(0x71a422,0);assert(get(0)==55);options_load(path);assert(get(0)==55);
 const unsigned speeds[]={10,20,55,90,125,150};
 for(unsigned i=0;i<6;i++){set(0x71a422,speeds[i]);set(0x6b4772,125);assert(get(0)==speeds[i]);options_load(path);assert(get(0)==speeds[i]);}
 /* Exercise the actual consumer wrappers with a replaced commentary object,
  * without relying on the screen-builder getter being called beforehand. */
 const uint32_t human=0x10000,context=0x20000,old_match=0x40000,new_match=0x50000;
 wr32(g_mem,human+0x57,context);wr32(g_mem,0xb74c26,0x90000);
 for(unsigned i=0;i<6;i++){
     unsigned speed=speeds[i];set(0x71a422,speed);set(0x6b4772,125);expected_speed=speed;
     assert(get(0x90000)==speed && get(0x91000)==125);
     assert(rt_commentary_speed(125)==speed);
     for(unsigned phase=0;phase<4;phase++){
         /* Start, tactics return, halftime, next match each reconstruct/reset. */
         uint32_t active=phase%2?new_match:old_match,stale=phase%2?old_match:new_match;
         wr32(g_mem,context+0x8f7a,active);g_mem[active+0x2db0]=125;g_mem[stale+0x2db0]=150;
         active_step(human);assert(g_mem[active+0x2db0]==speed && g_mem[stale+0x2db0]==150);
         /* A standalone line must recover the preference too. */
         g_mem[active+0x2db0]=125;cpu=(Cpu){.esp=0x2000,.ecx=active};f_006d7b00();
         assert(cpu.esp==0x2024&&cpu.eax==0x2468&&g_mem[active+0x2db0]==speed);
     }
#ifdef TEST_COMMENTARY_HOOKS
     hooks(speed);
#endif
 }
 assert(steps==24 && lines==48);
 unsigned before_steps=steps;active_step(0);assert(steps==before_steps+1);
 assert(options_set(OPT_COMMENTARY_SPEED,"native"));expected_speed=125;
 assert(rt_commentary_speed(150)==150);wr32(g_mem,context+0x8f7a,new_match);g_mem[new_match+0x2db0]=125;active_step(human);
 /* Gold and match controls share the SAME saved option. Recover any native
  * write occurring after renderer entry without losing the latest user choice. */
 assert(options_set(OPT_COMMENTARY_SPEED,"55"));
 for(unsigned i=0;i<6;i++){
  char word[16];snprintf(word,sizeof word,"%u",speeds[i]);
  assert(options_set(OPT_COMMENTARY_SPEED,word));options_load(path);
  rt_commentary_choose(speeds[(i+1)%6]);
  char changed[16];snprintf(changed,sizeof changed,"%u",speeds[(i+1)%6]);
  assert(!strcmp(options_string(OPT_COMMENTARY_SPEED),changed));options_load(path);
  assert(get(0)==speeds[(i+1)%6]);
  assert(options_set(OPT_COMMENTARY_SPEED,word));expected_speed=speeds[i];
  wr32(g_mem,context+0x8f7a,new_match);g_mem[new_match+0x2db0]=150;
  active_step(human);assert(g_mem[new_match+0x2db0]==speeds[i]);
#ifdef TEST_COMMENTARY_HOOKS
  for(unsigned raw=0;raw<256;raw++){
   cpu=(Cpu){.esp=0x2000,.esi=new_match,.ecx=new_match,.eax=0x12345600u|raw,.ebx=13,.edx=17};Cpu before=cpu;
   g_mem[new_match+0x2db0]=(uint8_t)raw;speed_delay_hook();
   assert(cpu.eax==((before.eax&0xffffff00u)|speeds[i]));before.eax=cpu.eax;
   assert(!memcmp(&cpu,&before,sizeof cpu)&&g_mem[new_match+0x2db0]==speeds[i]);
   g_mem[new_match+0x2db0]=(uint8_t)raw;speed_pause_hook();
   assert(hook_zf==(speeds[i]==10||speeds[i]==20));
  }
  cpu=(Cpu){.esp=0x2000,.ecx=new_match,.eax=125};Cpu before=cpu;
  speed_choice_hook();assert(g_mem[new_match+0x2db0]==125&&!memcmp(&cpu,&before,sizeof cpu));
  assert(!strcmp(options_string(OPT_COMMENTARY_SPEED),"125"));
#endif
 }
 assert(options_set(OPT_COMMENTARY_SPEED,"native"));
 rt_commentary_choose(90);assert(get(0)==90); /* Match changes are reflected in Gold after reloading settings. */
 uint32_t f=0x10000,c=0x11000,friendly=0x12000;
 wr32(g_mem,0xae2c74,friendly);wr32(g_mem,friendly+4,c);wr32(g_mem,0xae2378,1000);wr32(g_mem,f+0x14,c);wr32(g_mem,c,42);
 wr16(g_mem,0xae2c92,2001);wr16(g_mem,0xae2c90,5);wr16(g_mem,f+0x28,2001);wr16(g_mem,f+0x2a,5);
 wr16(g_mem,f+0x4d,0xa537);starter_fixture_subs(f);assert(rd16(g_mem,f+0x4d)==0xa599);
 assert(options_set(OPT_STARTER_FIVE_SUBS,"off"));wr16(g_mem,f+0x4d,0xa537);starter_fixture_subs(f);assert(rd16(g_mem,f+0x4d)==0xa599);
 wr32(g_mem,friendly+4,0x13000);wr32(g_mem,c,900);starter_fixture_subs(f);assert(rd16(g_mem,f+0x4d)==0xa599);
 wr32(g_mem,c,42);wr16(g_mem,f+0x4d,0xa537);starter_fixture_subs(f);assert(rd16(g_mem,f+0x4d)==0xa537);
 assert(options_set(OPT_STARTER_FIVE_SUBS,"on"));starter_fixture_subs(f);assert(rd16(g_mem,f+0x4d)==0xa559);
 wr16(g_mem,f+0x2a,4);wr16(g_mem,f+0x4d,0xa537);starter_fixture_subs(f);assert(rd16(g_mem,f+0x4d)==0xa537);
 free(g_mem);unlink(path);rmdir(dir);puts("Match preferences: six speeds persist at start/tactics/halftime/next match, actual and stale objects, nested/direct lines and friendly rules passed");
}
