#include "win.h"
#include "options.h"
#include "winscale.h"
#include <SDL.h>
#include <assert.h>
#include <stdio.h>
#include <limits.h>
uint32_t rt_screen_w,rt_screen_h;
char win_user_dir[1024]="/tmp/bosman-desktop-test";
static int selected,width,height,fail,queried;
int options_enum(OptionId id){assert(id==OPT_DISPLAY);return selected;}
int options_bool(OptionId id){assert(id==OPT_REMEMBER_WINDOW);return 0;}
FILE *host_fopen(const char *p,const char *m){return fopen(p,m);}
int SDL_GetPointDisplayIndex(const SDL_Point *p){(void)p;return 0;}
int SDL_GetDesktopDisplayMode(int display,SDL_DisplayMode *m)
{assert(display==0);queried++;m->w=width;m->h=height;return fail;}
static void choose(int w,int h,int error)
{rt_screen_w=1280;rt_screen_h=800;width=w;height=h;fail=error;queried=0;win_choose_display_size();}
int main(void)
{
 selected=DISPLAY_DESKTOP;
 const int modes[][2]={{1280,800},{1366,768},{1920,1080},{2560,1440},{2047,2047}};
 for(unsigned i=0;i<sizeof modes/sizeof *modes;i++){
  choose(modes[i][0],modes[i][1],0);
  assert(queried==1 && rt_screen_w==(uint32_t)width && rt_screen_h==(uint32_t)height);
 }
 /* 4K/5K/8K and ultrawide/portrait must preserve their exact aspect ratio,
  * while the two buffers leave at least half the static allocator unused. */
 const int large[][2]={{3840,2160},{5120,2880},{7680,4320},{7680,2160},{2160,3840},{INT_MAX,INT_MAX}};
 for(unsigned i=0;i<sizeof large/sizeof *large;i++){
  choose(large[i][0],large[i][1],0);
  assert(rt_screen_w>=800 && rt_screen_h>=600);
  assert(rt_screen_w<(uint32_t)width && rt_screen_h<(uint32_t)height);
  assert((uint64_t)rt_screen_w*(uint32_t)height==(uint64_t)rt_screen_h*(uint32_t)width);
  assert(winscale_surface_pair((int)rt_screen_w,(int)rt_screen_h)<=WIN_STATIC_SIZE/2u);
 }
 assert(winscale_surface_pair(5120,2880)==58982528u);
 /* A square at the pixel-budget boundary needs space for alignment/objects. */
 choose(2048,2048,0);assert(rt_screen_w==2047 && rt_screen_h==2047);
 /* Coprime dimensions cannot be scaled exactly and must use the safe fallback. */
 choose(5003,3001,0);assert(rt_screen_w==1280 && rt_screen_h==800);
 choose(1920,1080,-1);assert(rt_screen_w==1280 && rt_screen_h==800);
 choose(640,480,0);assert(rt_screen_w==1280 && rt_screen_h==800);
 selected=DISPLAY_WIDESCREEN;choose(1920,1080,0);assert(!queried && rt_screen_w==1280 && rt_screen_h==800);
 selected=DISPLAY_CLASSIC;rt_screen_w=800;rt_screen_h=600;win_choose_display_size();assert(rt_screen_w==800 && rt_screen_h==600);
 puts("Desktop layout: bounded surface budget, 4K/5K/8K scaling, exact aspect ratios, arithmetic extremes, boundaries and fallbacks passed");
}
