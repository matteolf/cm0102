#define SDL_MAIN_HANDLED
#include "winpresent.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static void run(int pw,int ph,int ow,int oh)
{
 SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,ow,oh,32,SDL_PIXELFORMAT_ARGB8888);assert(surface);
 SDL_Renderer *r=SDL_CreateSoftwareRenderer(surface);assert(r);
 SDL_Texture *texture=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,pw,ph);assert(texture);
 uint32_t *pixels=malloc((size_t)pw*ph*4),*out=malloc((size_t)ow*oh*4);assert(pixels && out);
 for(int i=0;i<pw*ph;i++)pixels[i]=0xff336699u;
 assert(!SDL_UpdateTexture(texture,NULL,pixels,pw*4));
 /* Reproduce the old bands, then exercise the actual production presentation. */
 winpresent_view(r,pw,ph,0);SDL_SetRenderDrawColor(r,0,0,0,255);SDL_RenderClear(r);SDL_RenderCopy(r,texture,NULL,NULL);
 SDL_RenderSetLogicalSize(r,0,0);assert(!SDL_RenderReadPixels(r,NULL,SDL_PIXELFORMAT_ARGB8888,out,ow*4));assert(out[0]==0xff000000u);
 SDL_Rect picture={0,0,pw,ph};
 for(int pass=0;pass<4;pass++){
  winpresent_view(r,pw,ph,1);
  SDL_Texture *work=NULL;
  if(pass%2){
   work=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_TARGET,pw*2,ph*2);assert(work);
   assert(!SDL_SetRenderTarget(r,work));SDL_RenderCopy(r,texture,NULL,NULL);SDL_RenderSetScale(r,2,2);
   SDL_SetRenderDrawColor(r,255,0,0,255);SDL_Rect mark={pw/2,ph/2,2,2};SDL_RenderFillRect(r,&mark);
   SDL_SetRenderTarget(r,NULL);winpresent_view(r,pw,ph,1);
  }
  SDL_SetRenderDrawColor(r,0,0,0,255);SDL_RenderClear(r);SDL_RenderCopy(r,work?work:texture,NULL,&picture);
  SDL_RenderSetLogicalSize(r,0,0);assert(!SDL_RenderReadPixels(r,NULL,SDL_PIXELFORMAT_ARGB8888,out,ow*4));
  assert(out[0]==0xff336699u && out[ow-1]==0xff336699u && out[(oh-1)*ow]==0xff336699u && out[ow*oh-1]==0xff336699u);
  if(work){assert(out[(oh/2+1)*ow+ow/2+1]==0xffff0000u);SDL_DestroyTexture(work);}
  /* Returning to a window must restore aspect-preserving SDL input/layout. */
  winpresent_view(r,pw,ph,0);int lw=0,lh=0;SDL_RenderGetLogicalSize(r,&lw,&lh);assert(lw==pw && lh==ph);
 }
 free(pixels);free(out);SDL_DestroyTexture(texture);SDL_DestroyRenderer(r);SDL_FreeSurface(surface);
}
int main(void)
{
 SDL_SetMainReady();assert(!SDL_Init(0));
 run(800,600,1920,1080);run(1280,800,1920,1080);run(1280,800,3440,1440);
 SDL_Quit();puts("SDL presentation: old bars reproduced; full coverage, sharp target, overlay alignment and repeated window/fullscreen transitions passed");return 0;
}
