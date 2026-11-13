#ifdef _WIN32
/* The installed script uses a disposable Git index; no shell command text,
 * branch switch, stash or credentials are constructed by the preparer. */
static int send_ready_to_repo(const char *root,const char *repository)
{
 char script_path[2200],source_path[1800];HostStat st;
 if((size_t)snprintf(script_path,sizeof script_path,"%s/PlayerTools/upload_ready.ps1",root)>=sizeof script_path||host_stat(script_path,&st)||st.is_dir){
  fputs("Manca game/PlayerTools/upload_ready.ps1. Installa l'aggiornamento 07.\n",stderr);return 1;
 }
 if(!host_user_dir(source_path,sizeof source_path))return 1;
 wchar_t program[512],script[4096],repo[4096],source[4096],command[14000];
 unsigned n=GetSystemDirectoryW(program,512);
 if(!n||n+48>=512)return 1;wcscat(program,L"\\WindowsPowerShell\\v1.0\\powershell.exe");
 if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,script_path,-1,script,4096)||
    !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,repository,-1,repo,4096)||
    !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,source_path,-1,source,4096))return 1;
 /* Folder picker paths cannot contain quotes. Strip trailing separators so
  * Windows command-line quote parsing cannot consume a closing quote. */
 wchar_t *paths[]={repo,source};
 for(unsigned i=0;i<2;i++){size_t length=wcslen(paths[i]);while(length>3&&(paths[i][length-1]==L'\\'||paths[i][length-1]==L'/'))paths[i][--length]=0;if(wcschr(paths[i],L'"')||(length&&paths[i][length-1]==L'\\'))return 1;}
 if(swprintf(command,14000,L"\"%ls\" -NoLogo -NoProfile -ExecutionPolicy Bypass -File \"%ls\" -Repository \"%ls\" -SourceRoot \"%ls\"",program,script,repo,source)<0)return 1;
 STARTUPINFOW startup={0};PROCESS_INFORMATION child={0};startup.cb=sizeof startup;
 puts("Invia alla repo: esportazione e push da una copia temporanea. Attendi il risultato.");fflush(stdout);
 if(!CreateProcessW(program,command,NULL,NULL,FALSE,0,NULL,NULL,&startup,&child)){
  fprintf(stderr,"Impossibile avviare PowerShell (Windows %lu).\n",(unsigned long)GetLastError());return 1;
 }
 CloseHandle(child.hThread);DWORD result=1;
 int ok=WaitForSingleObject(child.hProcess,INFINITE)==WAIT_OBJECT_0&&GetExitCodeProcess(child.hProcess,&result);
 CloseHandle(child.hProcess);return ok&&result==0?0:1;
}
#endif
