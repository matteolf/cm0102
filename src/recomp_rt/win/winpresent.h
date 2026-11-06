#ifndef BOSMAN_WINPRESENT_H
#define BOSMAN_WINPRESENT_H
#include <SDL.h>
/* Fill preserves every part of the picture and covers the whole output.
 * Window mode retains SDL's aspect-preserving logical coordinates. */
void winpresent_view(SDL_Renderer *renderer,int width,int height,int fill);
#endif
