// Event handling and shell notifications. No polling timer runs when idle.
#ifdef DIEGE_TEST
S testLaunch;
bool testSelect=false;
#endif
void hideTip(){
    if(!tip)return;
    SendMessageW(tip,TTM_POP,0,0);
}
void updateTip(int code){
    if(!tip)return;
    hideTip();
    switch(code){
    case BAdd:tipText=L"新建分组";break;
    case BMenu:tipText=L"更多选项";break;
    case BHide:tipText=hotkey?L"收到托盘  ·  Ctrl + Alt + 空格":L"收到托盘";break;
    case BSearch:tipText=L"搜索桌面  ·  Ctrl + F";break;
    case BBack:case BCancel:tipText=L"返回分组  ·  Esc";break;
    case BPrev:tipText=L"上一页";break;
    case BNext:tipText=L"下一页";break;
    default:
        if(code>=BItem){
            auto& e=model.items[code-BItem];
            tipText=e.name+L"\n"+model.groups[model.index(e.group)].name+L"   ·   "+(model.roots.size()>1 && e.path.find(model.roots[1]+L"\\")==0?L"公共桌面":L"个人桌面");
        }else if(code>=BGroup){
            auto& g=model.groups[code-BGroup];tipText=g.name+L"   ·   右键管理分组";
        }else tipText.clear();
    }
    TOOLINFOW ti{sizeof(ti)};ti.hwnd=window;ti.uId=UINT_PTR(window);
    ti.uFlags=TTF_IDISHWND|TTF_SUBCLASS;ti.lpszText=tipText.data();
    SendMessageW(tip,TTM_UPDATETIPTEXTW,0,LPARAM(&ti));
}
void mouseMove(int x,int y){
    if(!tracking){
        TRACKMOUSEEVENT t{sizeof(t),TME_LEAVE,window,0};
        tracking=TrackMouseEvent(&t);
    }
    auto id=hit(x,y);
    if(pressed>=BItem && (abs(x-pressAt.x)>5||abs(y-pressAt.y)>5))dragging=true;
    if(dragging){
        dragX=x;dragY=y;SetCursor(LoadCursor(nullptr,id>=BGroup&&id<BItem?IDC_HAND:IDC_SIZEALL));
        hideTip();hover=id;invalidate();
    }else if(hover!=id){
        hover=id;updateTip(id);invalidate();
    }
}
void down(int x,int y){
    if(pressed||busy)return;
    int code=hit(x,y);toast.clear();hideTip();
    if(!code&&y<55){
        SendMessageW(window,WM_NCLBUTTONDOWN,HTCAPTION,GetMessagePos());
        return;
    }
    if(code){pressAt={x,y};pressed=code;SetCapture(window);invalidate();}
}
void up(int x,int y){
    if(!pressed)return;
    int from=pressed,to=hit(x,y);bool drag=dragging;
    pressed=0;dragging=false;
    if(GetCapture()==window)ReleaseCapture();
    if(drag&&from>=BItem&&to>=BGroup&&to<BItem)move(from-BItem,to-BGroup);
    else if(!drag&&from==to)activate(to);
    invalidate();pending();
}
void dropped(HDROP d){
    POINT pt{};DragQueryPoint(d,&pt);
    int dest=hit(un(pt.x),un(pt.y));
    if(dest>=BGroup&&dest<BItem&&!editing&&!busy&&!mapped(dest-BGroup)){
        int n=0;
        for(UINT i=0,count=DragQueryFileW(d,0xffffffff,nullptr,0);i<count;i++){
            UINT len=DragQueryFileW(d,i,nullptr,0);
            if(!len||len>32766)continue;
            S path(len+1,0);DragQueryFileW(d,i,path.data(),len+1);path.resize(len);
            for(auto& e:model.items)if(!lstrcmpiW(e.path.c_str(),path.c_str())){model.assign(e,dest-BGroup);n++;break;}
        }
        if(n){fit();indexBoards();info(L"已调整 "+to_wstring(n)+L" 个项目的分组");save();}
        else info(L"请拖入桌面上的文件、文件夹或快捷方式");
    }else info(L"请拖到分组图标或组名上");
    DragFinish(d);
}
bool key(UINT k){
    if(gesture||busy||pressed)return false;
    if(k==VK_ESCAPE){if(home()&&!editing)hide();else openGroup(-1);return true;}
    if(editing){if(k==VK_RETURN){commitName();return true;}return false;}
    if(k==VK_F5){hardRefresh();return true;}
    if(k=='F'&&(GetKeyState(VK_CONTROL)&0x8000)){beginSearch();return true;}
    if(k==VK_RETURN){
        if(kbd)activate(kbd);
        else if(searching&&!trim(query).empty()&&!visible.empty())activate(BItem+visible[page*perPage]);
        return true;
    }
    if(k==VK_NEXT||k==VK_PRIOR){flip(k==VK_NEXT?1:-1);return true;}
    if(searching&&(k==VK_LEFT||k==VK_RIGHT)&&!kbd)return false;
    if(k==VK_LEFT||k==VK_RIGHT||k==VK_UP||k==VK_DOWN||k==VK_TAB){
        vector<int> entries;
        for(auto& h:hits)if(h.first>=(home()?BGroup:BItem))entries.push_back(h.first);
        if(entries.empty())return true;
        auto it=std::find(entries.begin(),entries.end(),kbd);
        int n=int(entries.size()),delta=k==VK_UP?-5:k==VK_DOWN?5:k==VK_LEFT?-1:1;
        int at=it==entries.end()?0:((int(it-entries.begin())+delta+n*5)%n);
        kbd=entries[at];invalidate();return true;
    }
    return false;
}
void configure(){
    logo=LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(1));
    DWORD rounding=2,edge=ui::rgb(0xd2daed);
    DwmSetWindowAttribute(window,33,&rounding,sizeof(rounding));
    DwmSetWindowAttribute(window,34,&edge,sizeof(edge));
    edit=CreateWindowExW(0,L"EDIT",nullptr,WS_CHILD|ES_AUTOHSCROLL|ES_LEFT,0,0,0,0,window,HMENU(42),GetModuleHandleW(nullptr),nullptr);
    tip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,window,nullptr,GetModuleHandleW(nullptr),nullptr);
    if(tip){
        TOOLINFOW ti{sizeof(ti)};ti.hwnd=window;ti.uId=UINT_PTR(window);
        ti.uFlags=TTF_IDISHWND|TTF_SUBCLASS;ti.lpszText=tipText.data();
        SendMessageW(tip,TTM_ADDTOOLW,0,LPARAM(&ti));
        SendMessageW(tip,TTM_SETMAXTIPWIDTH,0,510);
        SendMessageW(tip,TTM_SETDELAYTIME,TTDT_INITIAL,520);
    }
    if(model.x!=INT_MIN&&model.y!=INT_MIN){
        anchorX=std::clamp(model.x,-200000,200000);anchorY=std::clamp(model.y,-200000,200000);positioned=true;
    }
    fit();
#ifndef DIEGE_TEST
    if(model.top)SetWindowPos(window,HWND_TOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
    hotkey=RegisterHotKey(window,1,MOD_CONTROL|MOD_ALT|MOD_NOREPEAT,VK_SPACE);
    taskbarMsg=RegisterWindowMessageW(L"TaskbarCreated");installTray();
#endif
    DragAcceptFiles(window,TRUE);
    thumbnails.start(model.config);
    resetWatches();
    rescan();
}
LRESULT handle(HWND hwnd,UINT msg,WPARAM w,LPARAM l){
    if(taskbarMsg&&msg==taskbarMsg){installTray();if(inBoards)SetTimer(hwnd,5,900,nullptr);return 0;}
    switch(msg){
    case WM_CREATE:configure();return 0;
    case WM_ERASEBKGND:return 1;
    case WM_PAINT:{
        PAINTSTRUCT ps{};HDC dc=BeginPaint(hwnd,&ps);
        RECT r{};GetClientRect(hwnd,&r);
        auto mem=CreateCompatibleDC(dc);
        auto bmp=CreateCompatibleBitmap(dc,r.right,r.bottom);
        if(mem&&bmp){
            auto prev=SelectObject(mem,bmp);
            paint(mem);BitBlt(dc,0,0,r.right,r.bottom,mem,0,0,SRCCOPY);SelectObject(mem,prev);
        }else paint(dc);
        if(bmp)DeleteObject(bmp);if(mem)DeleteDC(mem);EndPaint(hwnd,&ps);return 0;
    }
    case WM_CTLCOLOREDIT:SetTextColor(HDC(w),ui::rgb(ui::ink));SetBkColor(HDC(w),RGB(255,255,255));return LRESULT(white);
    case WM_COMMAND:
        if(HIWORD(w)==EN_CHANGE&&HWND(l)==edit&&searching&&!editing){
            wchar_t buf[256]{};GetWindowTextW(edit,buf,256);query=buf;page=0;layout();requestMore();
        }return 0;
    case WM_EXITSIZEMOVE:remember();fit();return 0;
    case WM_DPICHANGED:{
        RECT* r=(RECT*)l;
        if(!updating&&r){anchorX=r->right;anchorY=r->bottom;fit();}return 0;
    }
    case WM_DISPLAYCHANGE:if(edit)fit();if(inBoards)arrangeBoards(true);return 0;
    case WM_SETTINGCHANGE:if(edit&&w==SPI_SETWORKAREA){fit();if(inBoards)arrangeBoards(false);}break;
    case WM_SETCURSOR:
        if(LOWORD(l)==HTCLIENT&&HWND(w)==window){
            POINT pt{};GetCursorPos(&pt);ScreenToClient(window,&pt);
            SetCursor(LoadCursorW(nullptr,hit(un(pt.x),un(pt.y))?IDC_HAND:IDC_ARROW));return TRUE;
        }break;
    case WM_MOUSEMOVE:mouseMove(un(GET_X_LPARAM(l)),un(GET_Y_LPARAM(l)));return 0;
    case WM_MOUSELEAVE:tracking=false;hover=0;hideTip();invalidate();return 0;
    case WM_CAPTURECHANGED:pressed=0;dragging=false;invalidate();pending();return 0;
    case WM_LBUTTONDOWN:down(un(GET_X_LPARAM(l)),un(GET_Y_LPARAM(l)));return 0;
    // A second click in the same location may now be over an app or a script.
    case WM_LBUTTONDBLCLK:return 0;
    case WM_LBUTTONUP:up(un(GET_X_LPARAM(l)),un(GET_Y_LPARAM(l)));return 0;
    case WM_RBUTTONUP:menu(hit(un(GET_X_LPARAM(l)),un(GET_Y_LPARAM(l))));return 0;
    case WM_MOUSEWHEEL:if(!pressed)flip(GET_WHEEL_DELTA_WPARAM(w)<0?1:-1);return 0;
    case WM_DROPFILES:dropped(HDROP(w));return 0;
    case WM_HOTKEY:if(!busy&&!pressed&&!gesture){if(IsWindowVisible(hwnd)&&GetForegroundWindow()==hwnd)hide();else front();}return 0;
    case boardMsg:
        if(inBoards&&reinterpret_cast<HWND>(l)==GetForegroundWindow())checkDesktop(true);
        return 0;
    case reopenMsg:front();return 0;
    case trayMsg:
        if(l==WM_LBUTTONUP)front();
        if(l==WM_RBUTTONUP)menu(0,true);
        return 0;
    case loadedMsg:{
        UINT idx=UINT(w);
        if(UINT(w>>32)==epoch&&idx<model.items.size()&&!model.items[idx].icon){
            model.items[idx].icon=HICON(l);
            thumbnails.add(model.items[idx]);
            if(!dirty){dirty=true;SetTimer(hwnd,3,42,nullptr);}
        }else DestroyIcon(HICON(l));return 0;}
    case doneMsg:loading=false;invalidate();allPaint();pending();if(more&&!queued)loadSome();markReady();thumbnails.flush();return 0;
    case refreshMsg:if(queued)rescan();return 0;
    case WM_TIMER:
        if(w==1){KillTimer(hwnd,1);rescan();}
        if(w==2){KillTimer(hwnd,2);toast.clear();invalidate();}
        if(w==3){KillTimer(hwnd,3);dirty=false;invalidate();allPaint();}
        if(w==5){KillTimer(hwnd,5);wakeBoards(false);}
        if(w==6){KillTimer(hwnd,6);if(more&&!loading)loadSome();}
        if(w==desktopTimer){KillTimer(hwnd,desktopTimer);if(desktopStep)checkDesktop(false);}
        return 0;
    case WM_ENDSESSION:if(w)desktop.restore();return 0;
    case WM_CLOSE:DestroyWindow(hwnd);return 0;
    case WM_DESTROY:
        RemovePropW(window,L"DieGe.ReadyIconCount");
        shutdownBoards();
        if(installed)Shell_NotifyIconW(NIM_DELETE,&tray);
        if(hotkey)UnregisterHotKey(hwnd,1);
        for(DWORD i=0;i<watchCount;i++)FindCloseChangeNotification(watches[i]);
        watchCount=0;model.clearIcons();
        if(editFont)DeleteObject(editFont);
        DeleteObject(white);
        PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd,msg,w,l);
}
bool tick(DWORD ms){
    DWORD k=MsgWaitForMultipleObjectsEx(watchCount,watches,ms,QS_ALLINPUT,MWMO_INPUTAVAILABLE);
    if(k<watchCount){
        if(!FindNextChangeNotification(watches[k])){
            FindCloseChangeNotification(watches[k]);watches[k]=watches[--watchCount];
        }
        SetTimer(window,1,380,nullptr);
    }
    MSG msg{};
    while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
        if(msg.message==WM_QUIT)return false;
        if(msg.message==WM_KEYDOWN&&(msg.hwnd==window||msg.hwnd==edit)&&key(UINT(msg.wParam)))continue;
        if(msg.message==WM_MOUSEWHEEL&&msg.hwnd==edit)msg.hwnd=window;
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
    return k!=WAIT_FAILED;
}
