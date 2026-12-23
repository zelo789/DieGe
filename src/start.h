#ifdef DIEGE_TEST
#include "verify.h"
#endif
int main(){
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOOPENFILEERRORBOX);
#ifndef DIEGE_TEST
    HANDLE lock=CreateMutexW(nullptr,TRUE,L"Local\\DieGe.Desktop.1");
    if(lock&&GetLastError()==ERROR_ALREADY_EXISTS){
        HWND prev=FindWindowW(windowClass,nullptr);
        if(prev){DWORD pid=0;GetWindowThreadProcessId(prev,&pid);AllowSetForegroundWindow(pid);PostMessageW(prev,reopenMsg,0,0);}
        CloseHandle(lock);return 0;
    }
#endif
    HRESULT hr=OleInitialize(nullptr);
    INITCOMMONCONTROLSEX ctrls{sizeof(ctrls),ICC_WIN95_CLASSES};InitCommonControlsEx(&ctrls);
    Gdiplus::GdiplusStartupInput gsi;ULONG_PTR token=0;
    if(Gdiplus::GdiplusStartup(&token,&gsi,nullptr)!=Gdiplus::Ok)return 2;
    auto instance=GetModuleHandleW(nullptr);
    WNDCLASSEXW wc{sizeof(wc)};
#ifdef DIEGE_TEST
    wc.lpszClassName=L"DieGe.Local.Verify";
    // WM_CREATE immediately scans the configured roots. Never use the user's
    // desktop, shortcuts or persisted layout in a verification build.
    if(!prepareDemo()){
        std::fprintf(stderr,"Could not create isolated demo data.\n");
        Gdiplus::GdiplusShutdown(token);
        if(SUCCEEDED(hr))OleUninitialize();
        return 11;
    }
#else
    wc.lpszClassName=windowClass;
    app.model.init();
#endif
    wc.hInstance=instance;wc.lpfnWndProc=proc;
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
    wc.style=CS_DROPSHADOW|CS_DBLCLKS;
    if(!RegisterClassExW(&wc))return 3;
    auto hwnd=CreateWindowExW(WS_EX_TOOLWINDOW,wc.lpszClassName,appName,WS_POPUP|WS_CLIPCHILDREN,
        0,0,548,200,nullptr,nullptr,instance,nullptr);
    if(!hwnd)return 4;
    int rc=0;
#ifdef DIEGE_TEST
    rc=verify();DestroyWindow(hwnd);
#else
    app.initBoards();
    if(app.model.boards&&app.installed&&!app.model.roots.empty())app.boardMode(true,false);
    else {ShowWindow(hwnd,SW_SHOWNORMAL);UpdateWindow(hwnd);}
    while(app.tick(INFINITE)){}
    if(lock){ReleaseMutex(lock);CloseHandle(lock);}
#endif
    Gdiplus::GdiplusShutdown(token);
    if(SUCCEEDED(hr))OleUninitialize();
    return rc;
}
