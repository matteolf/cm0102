/* Exercise the unmodified options builder with recorded widget calls.
 * Checks logical rectangles, not rendered pixels or the Windows display. */
#include "../../src/recomp_rt/win/options_screen.c"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>

Cpu cpu; Fpu fpu; uint8_t *g_mem; int rt_unwinding;
uint32_t rt_screen_w=800,rt_screen_h=600;
const uint32_t rt_site_options_item=0,rt_site_main_poll=0;
static uint32_t slots[3];
static int large_fonts, area_count, row_controls, text_count;
static struct {int x1,y1,x2,y2,columns;} rectangles[128];
static struct {int x1,y1,x2,y2;char value[1200];} texts[128];
uint32_t rt_alloc_zero(uint32_t size) {(void)size;return 0x20000;}
int options_enum(OptionId id){return id==OPT_NICK_LARGER_FONTS?large_fonts:0;}
int options_bool(OptionId id){(void)id;return 1;}
const char *options_string(OptionId id){(void)id;return "off";}
int win_short_screen(void){return 0;}
const char *win_last_save_folder(void){return "C:/Users/Player/Documents/CM/Saved Games";}
const char *win_save_folder(void){return win_last_save_folder();}
void dbfolders_label(const char *s,char *out,size_t size){snprintf(out,size,"%s",s);}
uint32_t rt_callback(uint32_t fn,int n,const uint32_t *args)
{
    (void)n;
    if(fn==NODE_SLOT)return slots[args[0]];
    if(fn==SET_SLOT){slots[args[0]]=args[1];return 0;}
    if(fn==AREA_CREATE){
        int id=area_count++;assert(id<128);
        rectangles[id]=(typeof(rectangles[0])){args[0],args[1],args[2],args[3],args[4]};
        if(args[1]>=176 && args[1]<473){
            assert(args[0]==CONTROL_X1 && args[2]==ROW_X2);
            assert(args[3]<473);row_controls++;
        }
        return id;
    }
    if(fn==BOX_TEXT){
        assert(text_count<128);
        typeof(texts[0]) *t=&texts[text_count++];
        t->x1=args[0];t->y1=args[1];t->x2=args[2];t->y2=args[3];
        snprintf(t->value,sizeof t->value,"%s",(char*)g_mem+args[9]);
        if(t->y1>=176 && t->y1<473){
            assert(t->x1>=ROW_X1 && t->x2<=ROW_X2);
            assert(t->y2<473); /* notes and paths must stop above page controls */
        }
        return 0;
    }
    if(fn==CELL_LABEL || fn==CELL_BUTTON){
        assert(args[0]<(unsigned)area_count);
        assert(args[1]<(unsigned)rectangles[args[0]].columns);
        return 0;
    }
    return 0;
}
static void localized_options(void)
{
    static const char *const titles[] = {
        "Gold Edition Options", "Gold Edition Options", "Options Gold Edition", "Gold Edition-Optionen",
        "Opzioni Gold Edition", "Opciones de Gold Edition", "Gold Edition-indstillinger", "Gold Edition-opties",
        "Gold Edition-innstillinger", "Op\xe7\xf5""es Gold Edition", "Gold Edition-inst\xe4llningar",
        "Gold Edition Options", "Gold Edition Options",
    };
    static const char *const enabled[] = {
        "On", "On", "Oui", "An", "S\xec", "S\xed", "Til", "Aan", "P\xe5", "Sim", "P\xe5", "On", "On",
    };
    for (unsigned locale = 0; locale < sizeof titles / sizeof *titles; locale++) {
        wr32(g_mem, 0x9eb2dcu, locale);
        slots[0] = 1;
        slots[2] = 0;
        area_count = row_controls = text_count = 0;
        options_build();
        assert(!strcmp(texts[0].value, titles[locale]));
        assert(!strcmp(options_screen_title(), titles[locale]));
        assert(!strcmp(option_text("On"), enabled[locale]));
        assert(!strcmp(option_text("C:/Saves"), "C:/Saves"));
    }
    wr32(g_mem, 0x9eb2dcu, UINT32_MAX);
    assert(!strcmp(options_screen_title(), "Gold Edition Options"));
    wr32(g_mem, 0x9eb2dcu, UI_ENGLISH);
}

int main(void)
{
    g_mem=calloc(1,16*1024*1024);assert(g_mem);
    wr32(g_mem,DISPLAYS,0x10000);
    localized_options();
    for(int mode=0;mode<3;mode++)for(large_fonts=0;large_fonts<2;large_fonts++)for(int tab=1;tab<=5;tab++){
        rt_screen_w=mode==0?800:mode==1?1280:1920;
        int count=0;for(int i=0;i<ROW_COUNT;i++)if(rows[i].tab==tab)count++;
        int per_page=large_fonts?5:6,pages=(count+per_page-1)/per_page;
        for(int page=0;page<pages;page++){
            slots[0]=tab;slots[2]=page;area_count=row_controls=text_count=0;
            options_build();
            assert(row_controls==(count-page*per_page<per_page?count-page*per_page:per_page));
            for(int i=0;i<text_count;i++){
                if(texts[i].y1<176 || texts[i].y1>=473)continue;
                for(int a=0;a<area_count;a++) {
                    if(rectangles[a].y1<176 || rectangles[a].y1>=473)continue;
                    assert(texts[i].y2<rectangles[a].y1 || rectangles[a].y2<texts[i].y1 ||
                           texts[i].x2<rectangles[a].x1 || rectangles[a].x2<texts[i].x1);
                }
                for(int j=i+1;j<text_count;j++){
                    if(texts[j].y1<176 || texts[j].y1>=473)continue;
                    assert(texts[i].y2<texts[j].y1 || texts[j].y2<texts[i].y1 ||
                           texts[i].x2<texts[j].x1 || texts[j].x2<texts[i].x1);
                }
            }
        }
    }
    free(g_mem);puts("options layout: all tabs/pages at 3 resolutions, normal/large fonts passed");
}
