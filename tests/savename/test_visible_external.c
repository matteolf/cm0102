/* Real path resolver and file copies, including legacy overlay recovery. */
#include "../../src/recomp_rt/win/files.c"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <unistd.h>
char win_game_dir[1024],win_exe_path[1024];int win_trace;
int options_bool(OptionId id){return id==OPT_SAVE_BACKUPS;}
const char *options_string(OptionId id){(void)id;return "";}
int options_enum(OptionId id){(void)id;return DATABASE_3968;}
int dbfolders_path(const char *root,const char *folder,char *out,size_t room){(void)root;(void)folder;(void)out;(void)room;assert(0);return 0;}
static char opened[2048];
int __wrap_host_open_folder(const char *path){snprintf(opened,sizeof opened,"%s",path);return 1;}
static void put(const char *path,const char *s){make_parents(path);FILE *f=fopen(path,"wb");assert(f);fputs(s,f);assert(!fclose(f));}
static void equals(const char *path,const char *s){char b[64]={0};FILE *f=fopen(path,"rb");assert(f);size_t n=fread(b,1,sizeof b-1,f);assert(n==strlen(s)&&!strcmp(b,s));fclose(f);}
static void cleanup(const char *dir){HostDir *d=host_opendir(dir);assert(d);const char *n;while((n=host_readdir(d))){if(!strcmp(n,".")||!strcmp(n,".."))continue;char p[2400];snprintf(p,sizeof p,"%s/%s",dir,n);if(is_dir(p))cleanup(p);else assert(!host_unlink(p));}host_closedir(d);assert(!host_rmdir(dir));}
int main(void)
{
 char root[]="/tmp/gold-visible-save-XXXXXX";assert(mkdtemp(root));snprintf(win_game_dir,sizeof win_game_dir,"%s/game",root);assert(!host_mkdir(win_game_dir));snprintf(win_user_dir,sizeof win_user_dir,"%s/user",root);assert(!host_mkdir(win_user_dir));
 char folder[1800],physical[2048],legacy[2048],virtual[2048],resolved[2048];snprintf(folder,sizeof folder,"%s/Il mio Drive/cmgames",root);snprintf(physical,sizeof physical,"%s/milan.sav",folder);assert(user_form(physical,legacy,sizeof legacy));put(legacy,"latest legacy save");win_windows_path(physical,virtual,sizeof virtual);
 assert(win_existing_file(virtual,resolved,sizeof resolved));assert(!strcmp(resolved,physical));equals(physical,"latest legacy save");equals(legacy,"latest legacy save");assert(win_open_save_locations()&&!strcmp(opened,folder));
 int fd=win_create_file(virtual);assert(fd>=0);assert(host_write(fd,"new visible save",16)==16);host_close(fd);assert(win_existing_file(virtual,resolved,sizeof resolved));equals(resolved,"new visible save");equals(legacy,"latest legacy save"); /* old copy is never replayed */
 snprintf(physical,sizeof physical,"%s/conflict.sav",folder);assert(user_form(physical,legacy,sizeof legacy));put(legacy,"newer private copy");put(physical,"existing visible copy");win_windows_path(physical,virtual,sizeof virtual);assert(win_existing_file(virtual,resolved,sizeof resolved));assert(!strcmp(resolved,physical));equals(physical,"existing visible copy");equals(legacy,"newer private copy");
 char recovery[2048];snprintf(recovery,sizeof recovery,"%s/conflict-recuperato-1.sav",folder);equals(recovery,"newer private copy");put(physical,"updated visible copy");assert(win_existing_file(virtual,resolved,sizeof resolved)&&!strcmp(resolved,physical));equals(resolved,"updated visible copy");equals(recovery,"newer private copy");
 /* Fresh external saves and temporary/final rename paths use the chosen folder. */
 snprintf(physical,sizeof physical,"%s/fresh.sav",folder);win_windows_path(physical,virtual,sizeof virtual);fd=win_create_file(virtual);assert(fd>=0);host_close(fd);assert(exists(physical));
 put(physical,"previous visible");assert(save_backup(physical,physical,0));assert(!exists(physical));char backup[2048];snprintf(backup,sizeof backup,"%s/backups/fresh.1.sav",folder);equals(backup,"previous visible");
 snprintf(physical,sizeof physical,"%s/standard.sav",win_game_dir);win_windows_path(physical,virtual,sizeof virtual);fd=win_create_file(virtual);assert(fd>=0);host_close(fd);assert(!exists(physical));snprintf(physical,sizeof physical,"%s/standard.sav",win_user_dir);assert(exists(physical));
 cleanup(root);puts("PASS: external save visible, spaces, legacy recovery, original retained, conflict preserved, no stale replay, exact folder opener and default overlay intact");return 0;
}
