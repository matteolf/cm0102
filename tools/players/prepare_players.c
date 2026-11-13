/* Offline executable: ZIP parsing and persistent preparation never run in the
 * game's startup path. Uses the same importer as the original import screen. */
#include "player_import.h"
#include "historical_names.h"
#include "season_records.h"
#include "win.h"
#include "../host.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#ifdef _WIN32
#include <windows.h>
#endif
Cpu cpu;Fpu fpu;uint8_t *g_mem;int rt_unwinding;
char win_game_dir[1024];
int season_records_merged(int i,const char **name,const uint8_t **data,size_t *size)
{(void)i;(void)name;(void)data;(void)size;return 0;}
void win_memory_file(const char *p,const uint8_t *d,size_t n)
{(void)p;(void)d;(void)n;fputs("Unexpected live overlay in offline preparer\n",stderr);abort();}
static int prepare_names(const char *base)
{
 const char *path=player_import_pack_path();if(!path)return 0;
 FILE *f=host_fopen(path,"rb");if(!f)return 0;uint8_t h[24];
 if(fread(h,1,24,f)!=24||memcmp(h,"BOSINPK1",8)){fclose(f);return 0;}
 uint32_t n=rd32(h,12);if(!n){fclose(f);return 1;}if(n>PLAYER_IMPORT_MAX_PLAYERS){fclose(f);return 0;}
 uint8_t *rows=malloc((size_t)n*432u+1);HistoricalNameRequest *names=calloc(n?n:1,sizeof *names);
 int ok=rows&&names&&fread(rows,432,n,f)==n;fclose(f);if(!ok){free(rows);free(names);return 0;}
 for(uint32_t i=0;i<n;i++)names[i]=(HistoricalNameRequest){(char*)rows+i*432+32,(char*)rows+i*432+84,(char*)rows+i*432+136};
 char error[400];int result=historical_names_prebuild(base,names,n,error,sizeof error);
 if(result<0)fprintf(stderr,"Preparazione nomi: %s\n",error);
 free(rows);free(names);return result>=0;
}
static int run(int argc,char **argv)
{
 char root[1800],source[1800],base[1800],report[3000];
 if(!host_program_path(root,sizeof root))return 1;
 char *slash=strrchr(root,'/');if(!slash)slash=strrchr(root,'\\');if(slash)*slash=0;else strcpy(root,".");
 if(argc>1)snprintf(source,sizeof source,"%s",argv[1]);else snprintf(source,sizeof source,"%s/game/Seasons",root);
 if(argc>2)snprintf(base,sizeof base,"%s",argv[2]);else snprintf(base,sizeof base,"%s/game/Data",root);
 if(argc>3){
#ifdef _WIN32
  _putenv_s("RECOMP_PLAYER_IMPORT_DIR",argv[3]);
#else
  setenv("RECOMP_PLAYER_IMPORT_DIR",argv[3],1);
#endif
 }
 HostDir *d=host_opendir(source);if(!d){fprintf(stderr,"Cartella ZIP non accessibile: %s\n",source);return 1;}
 char **paths=NULL;size_t used=0;const char *name;
 while((name=host_readdir(d))){size_t n=strlen(name);if(n<4||strcasecmp(name+n-4,".zip"))continue;
  if(used>=1000){host_closedir(d);return 1;}char **next=realloc(paths,(used+1)*sizeof *next);if(!next){host_closedir(d);return 1;}paths=next;
  size_t bytes=strlen(source)+n+2;paths[used]=malloc(bytes);if(!paths[used]){host_closedir(d);return 1;}snprintf(paths[used++],bytes,"%s/%s",source,name);
 }
 host_closedir(d);
 if(!used){fprintf(stderr,"Nessuno ZIP in %s\n",source);free(paths);return 1;}
 printf("Preparazione locale di %zu ZIP. Attendi il riepilogo finale.\n",used);fflush(stdout);
 int ok=player_import_archives((const char *const*)paths,used,report,sizeof report);puts(report);
 for(size_t i=0;i<used;i++)free(paths[i]);free(paths);if(!ok)return 1;
 ok=player_import_remove_existing(base,report,sizeof report);puts(report);if(!ok)return 1;
 ok=player_import_prepare_catalog(report,sizeof report);puts(report);if(!ok)return 1;
 /* Policy reconciliation can recover archived sources: exclude existing
  * identities again before sealing the processed source for new careers. */
 ok=player_import_remove_existing(base,report,sizeof report);puts(report);if(!ok||!prepare_names(base))return 1;
 printf("COMPLETATO. File elaborato: %s\nOra puoi aprire Gold Edition e creare una NUOVA PARTITA.\n",player_import_pack_path());
 return 0;
}
int main(int argc,char **argv)
{
 int result=run(argc,argv);
#ifdef _WIN32
 if(argc==1){puts(result?"Preparazione non completata. Premi Invio per chiudere.":"Premi Invio per chiudere.");getchar();}
#endif
 return result;
}
