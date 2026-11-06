#include "winpresent.h"
void winpresent_view(SDL_Renderer *r,int width,int height,int fill)
{
 if(!r || width<=0 || height<=0)return;
 if(fill){
  int w=0,h=0;
  SDL_RenderSetLogicalSize(r,0,0);
  SDL_RenderSetViewport(r,NULL);
  if(!SDL_GetRendererOutputSize(r,&w,&h) && w>0 && h>0)
   SDL_RenderSetScale(r,(float)w/width,(float)h/height);
 }else SDL_RenderSetLogicalSize(r,width,height);
}
