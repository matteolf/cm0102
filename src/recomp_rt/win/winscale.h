/* The scaling of the picture to the window (user32.c, 0.6.0 picture fill, spec
 * docs/specs/2026-10-21-picture-fill-spec.md).
 *
 * A window keeps the picture shape. Full screen fills the complete desktop
 * with independent X/Y scaling (winpresent.c), without bars or cropping.
 *
 * With the option sharp_picture ("sharp bilinear"), the game first draws its picture with nearest pixels
 * into a work texture of a whole number of times its size: the smallest whole number that is at least the
 * fit to the window. The work texture then goes to the window with linear filtering. So each letter keeps
 * an even shape, and only the edges of the pixels are soft. At a fit of 1 or less, no work texture is
 * needed: the picture goes to the window with linear filtering. Without the option, the picture always
 * goes to the window with linear filtering (a smooth, softer picture). */
#ifndef WINSCALE_H
#define WINSCALE_H

#include <stdint.h>

/* Primary and back buffer: RGB565, each allocation rounded to 16 bytes,
 * plus two 0x40-byte COM surface objects (ddraw.c:dd_CreateSurface).
 * Use 64-bit arithmetic before any multiplication. */
static inline uint64_t winscale_surface_pair(int w, int h)
{
    uint64_t pixels = (uint64_t)w * (uint64_t)h;
    return (((pixels * 2u + 15u) & ~UINT64_C(15)) * 2u) + 128u;
}

/* Largest layout with the EXACT monitor aspect ratio that fits the budget.
 * Reserve the remainder of the static arena for other runtime allocations.
 * The gcd makes the search bounded and avoids rounding/cropping the ratio. */
static inline int winscale_desktop_size(int w, int h, uint32_t budget, int *out_w, int *out_h)
{
    if (w < 800 || h < 600) return 0;
    int a = w, b = h;
    while (b) { int r = a % b; a = b; b = r; }
    int unit_w = w / a, unit_h = h / a;
    int lo = 0, hi = a;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2 + 1;
        if (winscale_surface_pair(unit_w * mid, unit_h * mid) <= budget) lo = mid;
        else hi = mid - 1;
    }
    if (unit_w * lo < 800 || unit_h * lo < 600) return 0;
    *out_w = unit_w * lo;
    *out_h = unit_h * lo;
    return 1;
}

/* The fit of a pic_w x pic_h picture to an out_w x out_h window (real pixels): the scale that keeps the
 * shape and fills the window in one direction. */
static inline double winscale_fit(int out_w, int out_h, int pic_w, int pic_h)
{
    if (out_w <= 0 || out_h <= 0 || pic_w <= 0 || pic_h <= 0) return 1;
    double fit = (double)out_w / pic_w;
    if ((double)out_h / pic_h < fit) fit = (double)out_h / pic_h;
    return fit;
}

/* The whole number for the work texture: 1 means no work texture. max_w x max_h: the largest texture of
 * the renderer (0: no limit). A fit just above a whole number, for example 2.0001, counts as that number. */
static inline int winscale_work_mode(int out_w, int out_h, int pic_w, int pic_h, int max_w, int max_h, int fill)
{
    double fit = winscale_fit(out_w, out_h, pic_w, pic_h);
    if(fill && out_w>0 && out_h>0 && pic_w>0 && pic_h>0){
        fit=(double)out_w/pic_w;
        if((double)out_h/pic_h>fit)fit=(double)out_h/pic_h;
    }
    int k = (int)fit;
    if (fit - k > 0.001) k++;
    if (k < 1) k = 1;
    while (k > 1 && ((max_w > 0 && pic_w * k > max_w) || (max_h > 0 && pic_h * k > max_h))) k--;
    return k;
}

static inline int winscale_work(int ow,int oh,int pw,int ph,int mw,int mh)
{return winscale_work_mode(ow,oh,pw,ph,mw,mh,0);}

/* SDL events use window coordinates (points), not high-DPI output pixels.
 * Use independent axes to agree with the full-desktop image. */
static inline int winscale_mouse_axis(int value,int window_size,int picture_size)
{
    if(window_size<=0 || picture_size<=0)return value;
    if(value<=0)return 0;
    if(value>=window_size)return picture_size-1;
    return (int)((int64_t)value*picture_size/window_size);
}

/* Full screen with a change of the screen to 800x600, as the original does: only in classic mode, and only
 * when the screen lists an 800x600 mode. Otherwise full screen keeps the desktop size. */
static inline int winscale_mode_change(int pic_w, int pic_h, int has_800x600)
{
    return pic_w == 800 && pic_h == 600 && has_800x600;
}

/* The hint for widescreen on a short screen: the picture is 1280x800 and the screen is less than 800 real
 * pixels high. */
#define WINSCALE_SHORT_SCREEN 800
static inline int winscale_short_screen(int pic_w, int screen_h)
{
    return pic_w > 800 && screen_h > 0 && screen_h < WINSCALE_SHORT_SCREEN;
}

#endif
