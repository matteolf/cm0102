#ifdef _WIN32
static int chosen_action;
static LRESULT CALLBACK management_proc(HWND w,UINT message,WPARAM wp,LPARAM lp)
{
 if(message==WM_COMMAND){chosen_action=LOWORD(wp);DestroyWindow(w);return 0;}
 if(message==WM_CLOSE){chosen_action=0;DestroyWindow(w);return 0;}
 if(message==WM_DESTROY){PostQuitMessage(0);return 0;}
 return DefWindowProcW(w,message,wp,lp);
}
static int management_choice(void)
{
 HINSTANCE instance=GetModuleHandleW(NULL);WNDCLASSW cls={0};cls.lpfnWndProc=management_proc;cls.hInstance=instance;cls.lpszClassName=L"GoldPlayerPackage10";cls.hCursor=LoadCursorW(NULL,MAKEINTRESOURCEW(32512));cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));cls.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassW(&cls);
 HWND w=CreateWindowExW(WS_EX_DLGMODALFRAME,cls.lpszClassName,L"Gestione pacchetto giocatori - aggiornamento 10",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU, (GetSystemMetrics(SM_CXSCREEN)-490)/2,(GetSystemMetrics(SM_CYSCREEN)-380)/2,490,380,NULL,NULL,instance,NULL);if(!w)return 0;
 CreateWindowW(L"STATIC",L"Il catalogo esistente si converte senza rileggere gli ZIP.\nGiocatori dal 1980; CSV solo con gli errori.",WS_CHILD|WS_VISIBLE,20,15,450,40,w,0,instance,NULL);
 const wchar_t *labels[]={L"Prepara dai database ZIP",L"Compatta pacchetto giocatori",L"Pulisci file elaborati",L"Reimporta correzioni CSV",L"Invia alla repo",L"Annulla"};
 const unsigned ids[]={1,2,3,4,6,5};
 for(unsigned i=0;i<6;i++)CreateWindowW(L"BUTTON",labels[i],WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_PUSHBUTTON,30,66+(int)i*39,420,32,w,(HMENU)(uintptr_t)ids[i],instance,NULL);
 ShowWindow(w,SW_SHOW);UpdateWindow(w);MSG m;while(GetMessageW(&m,NULL,0,0)>0){if(!IsDialogMessageW(w,&m)){TranslateMessage(&m);DispatchMessageW(&m);}}
 return chosen_action==5?0:chosen_action;
}
#endif
