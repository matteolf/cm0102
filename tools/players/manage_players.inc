#ifdef _WIN32
static int chosen_action;
static LRESULT CALLBACK management_proc(HWND w,UINT message,WPARAM wp,LPARAM lp)
{
 if(message==WM_COMMAND&&LOWORD(wp)==7){
  char folder[1600];
  if(!player_import_folder(folder,sizeof folder)||!host_open_folder(folder))
   MessageBoxW(w,L"Reports are available after the first ZIP import.",L"Import reports",MB_OK|MB_ICONINFORMATION);
  return 0;
 }
 if(message==WM_COMMAND){chosen_action=LOWORD(wp);DestroyWindow(w);return 0;}
 if(message==WM_CLOSE){chosen_action=0;DestroyWindow(w);return 0;}
 if(message==WM_DESTROY){PostQuitMessage(0);return 0;}
 return DefWindowProcW(w,message,wp,lp);
}
/* Read the published summary rather than opening the large player catalogue. */
static void import_history(HWND complete, HWND pending)
{
 char folder[1600],path[1800],line[2048];
 if(!player_import_folder(folder,sizeof folder)||
    (size_t)snprintf(path,sizeof path,"%s/riepilogo.txt",folder)>=sizeof path)return;
 FILE *f=host_fopen(path,"rb");
 if(!f)return;
 unsigned shown[2]={0};
 while(fgets(line,sizeof line,f)){
  size_t len=strlen(line);
  if(!len||line[len-1]!='\n'){
   int ch;while((ch=fgetc(f))!=EOF&&ch!='\n'){}
   continue;
  }
  char *marker=strstr(line,": COMPLETO; ");
  int partial=marker==NULL;
  if(partial)marker=strstr(line,": IN PARTE / RIFIUTATO; ");
  if(!marker||shown[partial]>=200)continue;
  *marker=0;
  wchar_t entry[2048];
  int converted=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,line,-1,entry,2048);
  if(!converted)converted=MultiByteToWideChar(1252,0,line,-1,entry,2048);
  if(converted) {
   SendMessageW(partial?pending:complete,LB_ADDSTRING,0,(LPARAM)entry);
   shown[partial]++;
  }
 }
 fclose(f);
}

static int management_choice(void)
{
 HINSTANCE instance=GetModuleHandleW(NULL);WNDCLASSW cls={0};cls.lpfnWndProc=management_proc;cls.hInstance=instance;cls.lpszClassName=L"GoldPlayerPackage10";cls.hCursor=LoadCursorW(NULL,MAKEINTRESOURCEW(32512));cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));cls.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassW(&cls);
 HWND w=CreateWindowExW(WS_EX_DLGMODALFRAME,cls.lpszClassName,L"Gold Edition — Import players",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU, (GetSystemMetrics(SM_CXSCREEN)-790)/2,(GetSystemMetrics(SM_CYSCREEN)-430)/2,790,430,NULL,NULL,instance,NULL);if(!w)return 0;
 CreateWindowW(L"STATIC",L"Import ZIP files or apply corrections from CSV.",WS_CHILD|WS_VISIBLE,20,15,345,40,w,0,instance,NULL);
 const wchar_t *labels[]={L"Import ZIP databases",L"Compact player package",L"Clean processed files",L"Re-import corrections CSV",L"Upload to repository",L"Open import reports",L"Cancel"};
 const unsigned ids[]={1,2,3,4,6,7,5};
 for(unsigned i=0;i<7;i++)CreateWindowW(L"BUTTON",labels[i],WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_PUSHBUTTON,20,60+(int)i*42,330,34,w,(HMENU)(uintptr_t)ids[i],instance,NULL);
 CreateWindowW(L"STATIC",L"Fully imported ZIP files",WS_CHILD|WS_VISIBLE,375,18,370,22,w,0,instance,NULL);
 HWND complete=CreateWindowExW(WS_EX_CLIENTEDGE,L"LISTBOX",NULL,WS_CHILD|WS_VISIBLE|WS_VSCROLL|WS_TABSTOP|LBS_NOINTEGRALHEIGHT,375,45,375,135,w,0,instance,NULL);
 CreateWindowW(L"STATIC",L"Partial or rejected ZIP files",WS_CHILD|WS_VISIBLE,375,190,370,22,w,0,instance,NULL);
 HWND pending=CreateWindowExW(WS_EX_CLIENTEDGE,L"LISTBOX",NULL,WS_CHILD|WS_VISIBLE|WS_VSCROLL|WS_TABSTOP|LBS_NOINTEGRALHEIGHT,375,216,375,135,w,0,instance,NULL);
 import_history(complete,pending);
 ShowWindow(w,SW_SHOW);UpdateWindow(w);MSG m;while(GetMessageW(&m,NULL,0,0)>0){if(!IsDialogMessageW(w,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}
 return chosen_action==5?0:chosen_action;
}
#endif
