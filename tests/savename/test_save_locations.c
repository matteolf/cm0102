/* Exercise the real virtual file layer's physical Explorer destinations. */
#include "win.h"
#include "options.h"
#include "host.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdlib.h>
#include <unistd.h>
char win_game_dir[1024],win_exe_path[1024];
static const char *custom="";
const char *options_string(OptionId id){assert(id==OPT_SAVE_FOLDER);return custom;}
static char opened[3][1400];static unsigned opens;
int __wrap_host_open_folder(const char *path){assert(opens<3);snprintf(opened[opens++],1400,"%s",path);return 1;}
int main(int argc,char **argv)
{
 (void)argv;char temp[]="/tmp/gold-save-locations-XXXXXX";assert(mkdtemp(temp));
 snprintf(win_game_dir,sizeof win_game_dir,"%s/game",temp);assert(!host_mkdir(win_game_dir));
 snprintf(win_user_dir,sizeof win_user_dir,"%s/user",temp);assert(!host_mkdir(win_user_dir));
 char chosen[1400],path[1400];snprintf(chosen,sizeof chosen,"%s/Visible Saves",temp);if(argc>1){custom=chosen;}
 snprintf(path,sizeof path,"%s/Legacy.SAV",win_game_dir);FILE *f=fopen(path,"wb");assert(f);fputs("untouched save",f);assert(!fclose(f));
 assert(win_open_save_locations());assert(!strcmp(opened[0],argc>1?chosen:win_user_dir));
 assert(opens==(argc>1?1u:2u));if(argc==1)assert(!strcmp(opened[1],win_game_dir));
 char data[32]={0};f=fopen(path,"rb");assert(f);assert(fread(data,1,31,f)==14);fclose(f);assert(!strcmp(data,"untouched save"));
 assert(!unlink(path));opens=0;assert(win_open_save_locations());assert(opens==1);
 if(argc>1)assert(!rmdir(chosen));assert(!rmdir(win_game_dir));assert(!rmdir(win_user_dir));assert(!rmdir(temp));
 puts("Physical save folders match virtual contributors; save bytes preserved");return 0;
}
