/* Offline executable: ZIP parsing and persistent preparation never run in the
 * game's startup path. Uses the same importer as the original import screen. */
#include "player_import.h"
#include "clean_zips.h"
#include "historical_names.h"
#include "season_records.h"
#include "subteam_preparation.h"
#include "win.h"
#include "../host.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#ifdef _WIN32
#define COBJMACROS
#include <windows.h>
#include <shobjidl.h>
#include <shlobj.h>
#include <shellapi.h>
#include <wchar.h>
#endif
Cpu cpu;Fpu fpu;uint8_t *g_mem;int rt_unwinding;
char win_game_dir[1024];
int season_records_merged(int i,const char **n,const uint8_t **d,size_t *s)
{(void)i;(void)n;(void)d;(void)s;return 0;}
void win_memory_file(const char *p,const uint8_t *d,size_t n)
{(void)p;(void)d;(void)n;fputs("Unexpected live overlay in offline preparer\n",stderr);abort();}
#define GOLD_REPAIR_DATABASES 1
#include "repair_career_clubs.inc"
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
#ifdef _WIN32
/* Explorer-style folder picker, initialized to the installation's Seasons
 * directory. Cancellation returns before any importer or catalogue write. */
static int select_folder(char *out,size_t room,const wchar_t *title,const wchar_t *button)
{
 HRESULT init=CoInitializeEx(NULL,COINIT_APARTMENTTHREADED|COINIT_DISABLE_OLE1DDE);
 if(FAILED(init)&&init!=RPC_E_CHANGED_MODE)return -1;
 IFileOpenDialog *dialog=NULL;IShellItem *item=NULL;PWSTR chosen=NULL;
 HRESULT hr=CoCreateInstance(&CLSID_FileOpenDialog,NULL,CLSCTX_INPROC_SERVER,&IID_IFileOpenDialog,(void**)&dialog);
 int result=-1;
 if(SUCCEEDED(hr)){
  FILEOPENDIALOGOPTIONS flags=0;hr=IFileOpenDialog_GetOptions(dialog,&flags);
  if(SUCCEEDED(hr))hr=IFileOpenDialog_SetOptions(dialog,flags|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_NOCHANGEDIR);
  IFileOpenDialog_SetTitle(dialog,title);
  IFileOpenDialog_SetOkButtonLabel(dialog,button);
  wchar_t initial[1800];
  if(MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,out,-1,initial,1800)){
   IShellItem *start=NULL;
   if(SUCCEEDED(SHCreateItemFromParsingName(initial,NULL,&IID_IShellItem,(void**)&start))){IFileOpenDialog_SetFolder(dialog,start);IShellItem_Release(start);}
  }
  if(SUCCEEDED(hr))hr=IFileOpenDialog_Show(dialog,GetConsoleWindow());
  if(hr==HRESULT_FROM_WIN32(ERROR_CANCELLED))result=0;
  else if(SUCCEEDED(hr)){
   hr=IFileOpenDialog_GetResult(dialog,&item);
   if(SUCCEEDED(hr))hr=IShellItem_GetDisplayName(item,SIGDN_FILESYSPATH,&chosen);
   if(SUCCEEDED(hr)&&WideCharToMultiByte(CP_UTF8,0,chosen,-1,out,(int)room,NULL,NULL)>0)result=1;
  }
 }
 if(chosen)CoTaskMemFree(chosen);if(item)IShellItem_Release(item);if(dialog)IFileOpenDialog_Release(dialog);
 if(SUCCEEDED(init))CoUninitialize();
 if(result<0)fprintf(stderr,"Impossibile selezionare la cartella ZIP (Windows %08lx).\n",(unsigned long)hr);
 return result;
}
static int select_source_folder(char *out,size_t room){return select_folder(out,room,L"add from downloaded database",L"Seleziona cartella ZIP");}
#endif

#include "manage_players.inc"
#include "upload_players.inc"
static int run(int argc,char **argv)
{
 char root[1800],source[1800],base[1800],report[3000];
 int clean_only=argc>1&&!strcmp(argv[1],"--clean-zips");
 int from_game=argc==3&&!strcmp(argv[1],"--from-game");
 int interactive=argc==1||(clean_only&&argc==2)||from_game;
 if(!host_program_path(root,sizeof root))return 1;
 char *slash=strrchr(root,'/');if(!slash)slash=strrchr(root,'\\');if(slash)*slash=0;else strcpy(root,".");
 if(argc==3&&!strcmp(argv[1],"--repair-db")){int ok=season_records_prepare_subteams(argv[2],report,sizeof report);puts(report);return ok?0:1;}
 if(argc==2&&!strcmp(argv[1],"--repair-clubs")){int ok=player_import_repair_clubs(report,sizeof report);puts(report);if(ok)ok=repair_career_clubs(root);if(ok)ok=repair_installed_databases(root);return ok?0:1;}
 if(argc==4&&!strcmp(argv[1],"--merge-historical-clubs"))return player_import_merge_historical_clubs(argv[2],argv[3])?0:1;
 if(argc==4&&!strcmp(argv[1],"--sync-independent-historical")){
  int ok=player_import_install_bundle(argv[2],report,sizeof report);
  puts(report);
  if(ok&&!prepare_names(argv[3]))fprintf(stderr,"Preparazione nomi rinviata: ripetere Prepara database prima di una nuova carriera.\n");
  return ok?0:1;
 }
 if(argc>1&&!strcmp(argv[1],"--sync-bundled")){
  char bundle[1900];snprintf(bundle,sizeof bundle,"%s/PlayerData/PlayerImports",root);
  int ok=player_import_install_all_bundles(report,sizeof report);puts(report);
  char user[1600],log[1800];if(host_user_dir(user,sizeof user)){
   snprintf(log,sizeof log,"%s/bundle-update.log",user);FILE *f=host_fopen(log,"wb");if(f){fprintf(f,"%s\n",report);fclose(f);}
  }
  if(ok){snprintf(base,sizeof base,"%s/Data",root);if(!prepare_names(base))fprintf(stderr,"Preparazione nomi rinviata: ripetere Prepara database prima di una nuova carriera.\n");}
  return ok?0:1;
 }
 int action=argc>1&&!strcmp(argv[1],"--send-repo")?6:argc>1&&!strcmp(argv[1],"--compact")?2:argc>1&&!strcmp(argv[1],"--prune")?3:argc>1&&!strcmp(argv[1],"--csv")?4:1;
#ifdef _WIN32
 if(interactive&&!clean_only){action=management_choice();if(!action)return 2;}
#endif
 if(action==6){
#ifdef _WIN32
  char repository[1800]="C:/cm0102";
  if(argc>2&&!interactive)snprintf(repository,sizeof repository,"%s",argv[2]);
  else {int selected=select_folder(repository,sizeof repository,L"Invia alla repo - seleziona il clone Git",L"Usa questa repo");if(selected<=0)return selected==0?2:1;}
  return send_ready_to_repo(root,repository);
#else
  fputs("Invio dal preparatore disponibile su Windows.\n",stderr);return 1;
#endif
 }
 if(action!=1){
  if(!from_game&&argc>3){
#ifdef _WIN32
   _putenv_s("RECOMP_PLAYER_IMPORT_DIR",argv[3]);
#else
   setenv("RECOMP_PLAYER_IMPORT_DIR",argv[3],1);
#endif
  }
  if(action==3){int ok=player_import_prune_obsolete(report,sizeof report);puts(report);return ok?0:1;}
  if(action==4){
   char **paths=NULL;size_t count=0;
   if(argc>2&&!interactive){paths=calloc(1,sizeof *paths);paths[0]=strdup(argv[2]);count=1;}
   else if(host_pick_csv_file("Correzioni giocatori",&paths,&count)!=1)return 2;
   int ok=count==1&&player_import_csv(paths[0],report,sizeof report);host_free_paths(paths,count);puts(report);
   if(ok){ok=player_import_consolidate(report,sizeof report);puts(report);}
   if(ok){snprintf(base,sizeof base,"%s",from_game?argv[2]:"");if(!*base)snprintf(base,sizeof base,"%s/Data",root);ok=player_import_remove_existing(base,report,sizeof report);puts(report);if(ok)ok=prepare_names(base);if(ok){ok=player_import_prune_obsolete(report,sizeof report);puts(report);}}
   return ok?0:1;
  }
  int ok=player_import_consolidate(report,sizeof report);puts(report);if(!ok)return 1;
  snprintf(base,sizeof base,"%s",from_game?argv[2]:argc>2?argv[2]:"");if(!*base)snprintf(base,sizeof base,"%s/Data",root);
  if(!player_import_remove_existing(base,report,sizeof report)){puts(report);fputs("Pacchetto consolidato; ripetere la preparazione con il database base corretto.\n",stderr);return 1;}puts(report);
  if(!prepare_names(base))return 1;
  ok=player_import_prune_obsolete(report,sizeof report);puts(report);return ok?0:1;
 }
 if(clean_only&&argc>2)snprintf(source,sizeof source,"%s",argv[2]);
 else if(!clean_only&&!from_game&&argc>1)snprintf(source,sizeof source,"%s",argv[1]);else snprintf(source,sizeof source,"%s/Seasons",root);
#ifdef _WIN32
 if(interactive){int selected=select_source_folder(source,sizeof source);if(selected<=0)return selected==0?2:1;}
#endif
 if(clean_only){char cleaned[1800];return player_zip_clean_folder(source,cleaned,sizeof cleaned)?0:1;}
#ifdef _WIN32
 if(interactive){
  int choice=MessageBoxW(GetConsoleWindow(),L"Vuoi pulire gli ZIP dai file non necessari prima della preparazione?\n\nSì: crea copie in ZIP-alleggeriti e usa quelle.\nNo: prepara dai file selezionati.\nGli originali vengono conservati.",L"Pulisci ZIP",MB_YESNOCANCEL|MB_ICONQUESTION|MB_DEFBUTTON2);
  if(choice==IDCANCEL)return 2;
  if(choice==IDYES){char cleaned[1800];if(!player_zip_clean_folder(source,cleaned,sizeof cleaned))return 1;snprintf(source,sizeof source,"%s",cleaned);}
 }
#endif
 if(argc>2)snprintf(base,sizeof base,"%s",argv[2]);else snprintf(base,sizeof base,"%s/Data",root);
 if(!from_game&&argc>3){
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
 /* Archives already apply automatic policy, reconcile corrections and
  * export CSVs. Split once after that final catalogue; do not reload it for
  * a second identical policy/export pass. */
 fprintf(stderr,"Preparazione: separazione giocatori nuovi e aggiornamenti database base\n");
 ok=player_import_remove_existing(base,report,sizeof report);puts(report);if(!ok)return 1;
 fprintf(stderr,"Preparazione: tabelle nomi\n");if(!prepare_names(base))return 1;
 fprintf(stderr,"Preparazione: verifica finale e rimozione generazioni obsolete\n");
 if(!player_import_prune_obsolete(report,sizeof report)){puts(report);return 1;}puts(report);
 printf("COMPLETATO. File elaborato: %s\nOra puoi creare una NUOVA PARTITA in Gold Edition.\n",player_import_pack_path());
 return 0;
}
int main(int argc,char **argv)
{
#ifdef _WIN32
 SetConsoleTitleW(L"add from downloaded database");
 HWND window=GetConsoleWindow();HICON icon=LoadIconW(GetModuleHandleW(NULL),MAKEINTRESOURCEW(1));
 if(window&&icon){SendMessageW(window,WM_SETICON,ICON_BIG,(LPARAM)icon);SendMessageW(window,WM_SETICON,ICON_SMALL,(LPARAM)icon);}
 /* main's CRT argv may use the local ANSI code page. The game's launcher
  * supplies UTF-16 paths; convert them explicitly before using UTF-8 host IO. */
 int wide_count=0;wchar_t **wide=CommandLineToArgvW(GetCommandLineW(),&wide_count);
 char **utf8=wide&&wide_count>0?calloc((size_t)wide_count,sizeof *utf8):NULL;
 int converted=utf8!=NULL;
 for(int i=0;converted&&i<wide_count;i++){
  int n=WideCharToMultiByte(CP_UTF8,0,wide[i],-1,NULL,0,NULL,NULL);
  if(n<=0||!(utf8[i]=malloc((size_t)n))||!WideCharToMultiByte(CP_UTF8,0,wide[i],-1,utf8[i],n,NULL,NULL))converted=0;
 }
 if(wide)LocalFree(wide);
 if(!converted){if(utf8){for(int i=0;i<wide_count;i++)free(utf8[i]);free(utf8);}fputs("Impossibile leggere gli argomenti del preparatore.\n",stderr);return 1;}
 argc=wide_count;argv=utf8;
#endif
 int result=run(argc,argv);
#ifdef _WIN32
 if((argc==1||(argc==2&&(!strcmp(argv[1],"--clean-zips")||!strcmp(argv[1],"--compact")||!strcmp(argv[1],"--prune")||!strcmp(argv[1],"--csv")||!strcmp(argv[1],"--send-repo")))||(argc==3&&!strcmp(argv[1],"--from-game")))&&result!=2){puts(result?"Operazione non completata. Premi Invio per chiudere.":"Premi Invio per chiudere.");getchar();}
#endif
 int code=result==2?(argc==3&&!strcmp(argv[1],"--from-game")?2:0):result;
#ifdef _WIN32
 for(int i=0;i<argc;i++)free(utf8[i]);free(utf8);
#endif
 return code;
}
