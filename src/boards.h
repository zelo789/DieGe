// Members of App. A real top-level, non-activating window per region.
// Only active gestures and filesystem changes trigger work.
struct Panel {
    HWND hwnd=nullptr,tip=nullptr;
    int id=-1,first=0,over=-1,selected=-1;
    vector<int> entries;
    S tipText;
};
Panel panels[maxGroups];
Surface desktop;
float unit=1;
RECT workArea{};
bool inBoards=false,boardDrag=false,flash=false,boardInit=false,desktopReady=false;
int gesture=0,source=-1,heldItem=-1,dropTarget=-1,fromRow=0;
POINT startPt{};
Layout startBox{};
HWINEVENTHOOK fgEvent=nullptr;
static constexpr UINT_PTR desktopTimer=7;
unsigned desktopStep=0;
bool raisedForDesktop=false;
static inline HWND receiver=nullptr;
static constexpr int pad=8, head=36, cellW=76, cellH=78;
enum : int { ROLL=401, ORGANIZE, QUICK, MOUNT, ALLROLL, ALLOPEN, SWITCH, STATUS,
        ALPHA1,ALPHA2,ALPHA3, OPENROOT, MYPC, BIN, BRING, TONES=440 };
int bp(int i)const{return ui::px(i,unit);}
int bu(int i)const{return int(std::lround(i/unit));}
int groupsCount()const{return int(model.groups.size());}
bool mapped(int i)const{return i>=0&&i<groupsCount()&&model.mounts.count(model.groups[i].id);}
Layout& pos(int i){return model.positions[model.groups[i].id];}
int cols(int j){return std::max(1,(pos(j).w-16)/cellW);}
int rows(int j){return std::max(1,(pos(j).h-46)/cellH);}
int lastRow(int j){return std::max(0,(int(panels[j].entries.size())+cols(j)-1)/cols(j)-rows(j));}
int boxH(int j){return pos(j).rolled?head:pos(j).h;}
void repaint(int j){if(j>=0&&j<groupsCount()&&panels[j].hwnd)InvalidateRect(panels[j].hwnd,nullptr,FALSE);}
void allPaint(){if(inBoards)for(int j=0;j<groupsCount();j++)repaint(j);}
void indexBoards(){
    for(int j=0;j<maxGroups;j++){
        auto& b=panels[j];b.over=b.selected=-1;
        if(j<groupsCount()){
            b.entries=model.filter(j);b.first=std::clamp(b.first,0,lastRow(j));
        }else b.entries.clear();
    }
    allPaint();
}
void bounds(){
    MONITORINFO mi{sizeof(mi)};
    GetMonitorInfoW(MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY),&mi);
    workArea=mi.rcWork;unit=GetDpiForSystem()/96.f;
    unit=std::min({unit,(workArea.right-workArea.left)/720.f,(workArea.bottom-workArea.top)/480.f});
}
int areaW(){return bu(workArea.right-workArea.left);}
int areaH(){return bu(workArea.bottom-workArea.top);}
void fix(Layout& b){
    b.w=std::clamp(b.w,168,areaW());b.h=std::clamp(b.h,124,areaH());
    b.x=std::clamp(b.x,0,areaW()-b.w);b.y=std::clamp(b.y,0,areaH()-b.h);
    b.tone=std::clamp(b.tone,0,5);
}
void drawBoard(int j,HDC dc){
    using namespace ui;
    auto& b=panels[j];auto& l=pos(j);
    const int back[]={0x202838,0x1c3453,0x193d3d,0x372c51,0x493435,0x242529};
    const int strip[]={0x303b50,0x294a70,0x275653,0x503e70,0x603e47,0x34363d};
    const int marker[]={0xc6a5ff,0x5ee0bc,0x7ab9ff,0xffc26e,0xf8a4b8,0x77deed,0xcdadff,0xb7e2a1,0xffb29e,0xb6cdff};
    const int t=l.tone,w=l.w,h=boxH(j);auto c=marker[j];
    Painter a(dc,unit);
    RECT r{0,0,bp(w)+2,bp(h)+2};
    HBRUSH fill=CreateSolidBrush(rgb(back[t]));FillRect(dc,&r,fill);DeleteObject(fill);
    a.box({0,0,w,head},0,strip[t]);
    a.box({12,11,4,14},2,c);
    int sz=a.text(model.groups[j].name,{24,0,w-121,head},14,0xffffff,true);
    int end=24+std::min(sz,w-121)+8;
    S total=to_wstring(b.entries.size());
    a.text(total,{end,1,38,head-1},12,0xc0cce1);
    if(mapped(j)&&w>275)a.text(L"映射",{w-113,0,42,head},11,0xc8d8ec,false,DT_CENTER);
    auto hoverButton=[&](int k,int x){
        if(b.over==k)a.box({x-13,5,26,26},7,0xffffff,37);
    };
    hoverButton(-3,w-48);hoverButton(-2,w-18);
    for(int i=-1;i<=1;i++)a.dot(float(w-48)+i*5.f,18,1.5f,0xeaf2ff);
    int dir=l.rolled?1:-1;
    a.line(w-23,18-dir*2,w-18,18+dir*2,0xf5f7ff,1.7f);
    a.line(w-18,18+dir*2,w-13,18-dir*2,0xf5f7ff,1.7f);
    if(!l.rolled){
        const int nc=cols(j),nr=rows(j),left=(w-nc*cellW)/2;
        if(b.entries.empty())a.text(mapped(j)?L"文件夹为空或不可用":L"将其他格子的图标拖到这里",{6,head,w-12,h-head},12,0xc6d3e8,false,DT_CENTER);
        for(int i=0;i<nc*nr;i++) {
            int offset=b.first*nc+i;if(offset>=int(b.entries.size()))break;
            int k=b.entries[offset];auto& item=model.items[k];
            int x=left+(i%nc)*cellW,y=40+(i/nc)*cellH;
            if(b.over==k||b.selected==k)a.box({x+1,y+1,cellW-2,cellH-2},7,0xffffff,b.selected==k?49:28);
            a.icon(item.icon,x+(cellW-33)/2,y+3,33);
            a.fileTitle(item.name,{x+5,y+38,cellW-10,17},0xffffff,12);
        }
        int last=lastRow(j);
        if(last>0){
            int track=h-head-17,thumb=std::max(14,track*nr/(last+nr));
            a.box({w-6,head+4+(track-thumb)*b.first/last,3,thumb},1,0xc2d0e4,175);
        }
        a.line(w-11,h-4,w-4,h-11,0x7c8aa2,1.1f);
        a.line(w-6,h-4,w-4,h-6,0x7c8aa2,1.1f);
    }
    if(dropTarget==j)a.box({1,1,w-2,h-2},10,c,48,c);
}
void placePanel(int j,bool down=false){
    auto& b=panels[j];auto& l=pos(j);if(!b.hwnd)return;
    fix(l);b.first=std::min(b.first,lastRow(j));
    int w=bp(l.w),h=bp(boxH(j));
    RECT old{};GetWindowRect(b.hwnd,&old);
    SetWindowPos(b.hwnd,down?HWND_BOTTOM:nullptr,workArea.left+bp(l.x),workArea.top+bp(l.y),w,h,
        SWP_NOACTIVATE|SWP_NOOWNERZORDER|(down?0:SWP_NOZORDER));
    if((old.right-old.left)!=w||(old.bottom-old.top)!=h){
        int radius=bp(19);
        auto mask=CreateRoundRectRgn(0,0,w+1,h+1,radius,radius);
        if(!SetWindowRgn(b.hwnd,mask,TRUE))DeleteObject(mask);
    }
    repaint(j);
}
void alphaBoard(int j){
    SetLayeredWindowAttributes(panels[j].hwnd,0,BYTE(std::clamp(model.alpha,155,255)),LWA_ALPHA);
}
void arrangeBoards(bool reset){
    bounds();
    vector<int> counts;
    for(int j=0;j<groupsCount();j++)counts.push_back(int(model.filter(j).size()));
    auto boxes=board::arrange(areaW(),areaH(),counts);
    for(int j=0;j<groupsCount();j++){
        auto& l=pos(j);auto b=boxes[j];
        if(reset||l.w<168||l.h<124||l.x<0||l.y<0||l.x>areaW()-168||l.y>areaH()-36){
            l.x=b.x;l.y=b.y;l.w=b.w;l.h=b.h;
            if(reset)l.rolled=0;
            panels[j].first=0;
        }
        fix(l);placePanel(j);
    }
    indexBoards();
}
static LRESULT CALLBACK panelProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_NCCREATE){
        auto cs=reinterpret_cast<CREATESTRUCTW*>(l);
        SetWindowLongPtrW(h,GWLP_USERDATA,LONG_PTR(cs->lpCreateParams));
    }
    auto ptr=reinterpret_cast<App*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if(ptr){
        for(int i=0;i<ptr->groupsCount();i++)if(ptr->panels[i].hwnd==h)
            return ptr->panelEvent(i,h,m,w,l);
    }
    return DefWindowProcW(h,m,w,l);
}
static void CALLBACK foreground(HWINEVENTHOOK,DWORD,HWND h,LONG,LONG,DWORD,DWORD){
    if(!receiver||!h)return;
    PostMessageW(receiver,boardMsg,0,LPARAM(h));
}
bool isPanel(HWND h) const {
    if(!h)return false;
    for(int i=0;i<groupsCount();++i)if(panels[i].hwnd==h)return true;
    return false;
}
// Show Desktop can move Progman/WorkerW *over* visible tool windows after
// the foreground notification. Put the group immediately above that host,
// preserving the order of regular application windows. Never use TOPMOST.
void stackPanels(HWND after) {
    const UINT flags=SWP_NOACTIVATE|SWP_NOOWNERZORDER|SWP_NOMOVE|SWP_NOSIZE;
    HDWP changes=BeginDeferWindowPos(groupsCount());
    HWND anchor=after;
    for(int i=0;changes&&i<groupsCount();++i){
        HWND h=panels[i].hwnd;
        changes=DeferWindowPos(changes,h,anchor,0,0,0,0,flags);
        if(after!=HWND_BOTTOM)anchor=h;
    }
    if(changes&&EndDeferWindowPos(changes))return;
    for(int i=groupsCount()-1;i>=0;--i)
        SetWindowPos(panels[i].hwnd,after,0,0,0,0,flags);
}
void stopDesktopCheck(){
    KillTimer(window,desktopTimer);desktopStep=0;
}
bool repairStack(HWND host){
    if(!host||!IsWindow(host))return false;
    HWND hidden=host;
    do {
        hidden=FindWindowExW(nullptr,hidden,L"DieGe.Desktop.Region.2",nullptr);
    }while(hidden&&!isPanel(hidden));
    if(!hidden)return false;
    HWND anchor=GetWindow(host,GW_HWNDPREV);
    for(int i=0;i<groupsCount()&&isPanel(anchor);i++)anchor=GetWindow(anchor,GW_HWNDPREV);
    if(!anchor||(GetWindowLongPtrW(anchor,GWL_EXSTYLE)&WS_EX_TOPMOST))anchor=HWND_TOP;
    stackPanels(anchor);
    return true;
}
void checkDesktop(bool initial){
    if(!inBoards||!boardInit||gesture||busy)return;
    HWND fg=GetForegroundWindow();
    if(!fg)return;
    HWND shell=GetShellWindow();
    HWND host=desktop.host();
    if(!host)host=shell;
    if(fg!=shell&&fg!=host){
        if(isPanel(fg)||fg==window)return;
        wchar_t cls[48]{};GetClassNameW(fg,cls,48);
        if(!lstrcmpW(cls,L"Shell_TrayWnd")||!lstrcmpW(cls,L"Shell_SecondaryTrayWnd"))return;
        stopDesktopCheck();
        if(raisedForDesktop){raisedForDesktop=false;stackPanels(HWND_BOTTOM);}
        return;
    }
    if(!host)return;
    if(initial){
        stopDesktopCheck();
        for(int i=0;i<groupsCount();i++){
            auto h=panels[i].hwnd;
            if(IsIconic(h)||!IsWindowVisible(h))ShowWindow(h,SW_SHOWNOACTIVATE);
        }
        if(desktop.needsRefresh())desktopReady=desktop.hide();
    }
    if(GetForegroundWindow()==fg&&repairStack(host))raisedForDesktop=true;
    // Explorer may finish the transition a few frames later. Probe only
    // during that short interval; no idle polling or repainting.
    static constexpr UINT delays[]={10,20,40,80,160,300};
    if(desktopStep<sizeof(delays)/sizeof(delays[0]))
        SetTimer(window,desktopTimer,delays[desktopStep++],nullptr);
}
void initBoards(){
    if(boardInit)return;
    boardInit=true;
    WNDCLASSEXW wc{sizeof(wc)};
    wc.hInstance=GetModuleHandleW(nullptr);wc.style=CS_DBLCLKS;
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.lpfnWndProc=panelProc;
    wc.lpszClassName=L"DieGe.Desktop.Region.2";RegisterClassExW(&wc);
#ifndef DIEGE_TEST
    receiver=window;
    desktop.recover();
    fgEvent=SetWinEventHook(EVENT_SYSTEM_FOREGROUND,EVENT_SYSTEM_FOREGROUND,nullptr,foreground,0,0,
                            WINEVENT_OUTOFCONTEXT|WINEVENT_SKIPOWNPROCESS);
#endif
}
void shutdownBoards(){
    stopDesktopCheck();inBoards=false;receiver=nullptr;
    if(fgEvent){UnhookWinEvent(fgEvent);fgEvent=nullptr;}
    desktop.restore();
    for(auto& b:panels)if(b.hwnd){DestroyWindow(b.hwnd);b.hwnd=nullptr;b.tip=nullptr;}
}
void wakeBoards(bool frontmost){
    if(!inBoards)return;
    for(int j=0;j<groupsCount();j++){
        auto h=panels[j].hwnd;
        if(IsIconic(h)||!IsWindowVisible(h))ShowWindow(h,SW_SHOWNOACTIVATE);
        SetWindowPos(h,frontmost?HWND_TOP:HWND_BOTTOM,0,0,0,0,SWP_NOSIZE|SWP_NOMOVE|SWP_NOACTIVATE|SWP_NOOWNERZORDER);
    }
    if(desktop.needsRefresh())desktop.hide();
    if(!frontmost)checkDesktop(true);
}
void markReady(){
    if(!inBoards||loading||queued)return;
    int icons=0;
    for(auto& e:model.items)if(e.icon)++icons;
    for(int j=0;j<groupsCount();j++)UpdateWindow(panels[j].hwnd);
    SetPropW(window,L"DieGe.ReadyIconCount",HANDLE(INT_PTR(icons+1)));
}
void syncBoards(bool reset=false){
    if(!boardInit)return;
    bool ok=true;
    for(int j=0;j<maxGroups;j++){
        auto& b=panels[j];b.id=j;
        if(j>=groupsCount()){
            if(b.hwnd){DestroyWindow(b.hwnd);b.hwnd=b.tip=nullptr;}continue;
        }
        if(!b.hwnd){
            auto ins=GetModuleHandleW(nullptr);
            b.hwnd=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_LAYERED,
                L"DieGe.Desktop.Region.2",model.groups[j].name.c_str(),WS_POPUP,
                0,0,0,0,nullptr,nullptr,ins,this);
            if(!b.hwnd){ok=false;continue;}
            b.tip=CreateWindowExW(WS_EX_TOPMOST,TOOLTIPS_CLASSW,nullptr,WS_POPUP|TTS_ALWAYSTIP|TTS_NOPREFIX,
                CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,b.hwnd,nullptr,ins,nullptr);
            if(b.tip){
                TOOLINFOW ti{sizeof(ti)};ti.hwnd=b.hwnd;ti.uId=UINT_PTR(b.hwnd);
                ti.uFlags=TTF_IDISHWND|TTF_SUBCLASS;ti.lpszText=b.tipText.data();
                SendMessageW(b.tip,TTM_ADDTOOLW,0,LPARAM(&ti));
                SendMessageW(b.tip,TTM_SETMAXTIPWIDTH,0,bp(440));
            }
        }else SetWindowTextW(b.hwnd,model.groups[j].name.c_str());
        alphaBoard(j);
    }
    arrangeBoards(reset);
    if(!ok){inBoards=false;model.boards=false;desktop.restore();front();info(L"无法创建所有分区，已恢复原桌面");}
    if(!inBoards)return;
#ifndef DIEGE_TEST
    for(int j=0;j<groupsCount();j++)if(!IsWindowVisible(panels[j].hwnd)){
        ShowWindow(panels[j].hwnd,SW_SHOWNOACTIVATE);
        placePanel(j,true);UpdateWindow(panels[j].hwnd);
    }
    if(!desktopReady){desktopReady=desktop.hide();if(!desktopReady)info(L"未能临时收起原图标，仍可使用分区");}
    checkDesktop(true);
    markReady();
#endif
}
void boardMode(bool enabled,bool persist=true){
    initBoards();
    inBoards=model.boards=enabled;
    if(enabled){syncBoards();if(inBoards)ShowWindow(window,SW_HIDE);}
    else{
        stopDesktopCheck();raisedForDesktop=false;
        desktop.restore();desktopReady=false;
        for(auto& p:panels)if(p.hwnd)ShowWindow(p.hwnd,SW_HIDE);
        front();openGroup(-1);
    }
    if(persist)save();
}
void alignBoxes(){
    arrangeBoards(true);save();
}
void toggleRoll(int j){
    pos(j).rolled=!pos(j).rolled;placePanel(j);save();
}
void scrollPanel(int j,int rowsDelta){
    auto& b=panels[j];
    int to=std::clamp(b.first+rowsDelta,0,lastRow(j));
    if(to!=b.first){b.over=-1;b.first=to;repaint(j);requestMore();}
}
int tileHit(int j,int x,int y) {
    auto& b=panels[j];int w=pos(j).w,h=boxH(j);
    if(x<0||x>=w||y<0||y>=h)return -1;
    if(y<head)return x>=w-33?-2:x>=w-65?-3:-4;
    if(x>w-14&&y>h-14)return -5;
    if(x>w-7)return -6;
    if(y>h-7)return -7;
    int n=cols(j);x-=(w-cellW*n)/2;y-=40;
    if(x<0||x>=n*cellW||y<0||y>=cellH*rows(j))return -1;
    int index=(b.first+y/cellH)*n+x/cellW;
    return index<int(b.entries.size())?b.entries[index]:-1;
}
int panelAt(POINT pt){
    auto h=WindowFromPoint(pt);
    for(int j=0;j<groupsCount();j++)if(h==panels[j].hwnd)return j;
    return -1;
}
void boardTip(int j,int target){
    auto& b=panels[j];if(!b.tip)return;
    SendMessageW(b.tip,TTM_POP,0,0);
    b.tipText=target>=0?model.items[target].name:target==-2?L"折叠 / 展开":target==-3?L"格子菜单":target==-4?
        (mapped(j)?model.mounts[model.groups[j].id]:S(L"拖动调整位置，双击收起")):L"";
    TOOLINFOW ti{sizeof(ti)};ti.hwnd=b.hwnd;ti.uId=UINT_PTR(b.hwnd);
    ti.uFlags=TTF_IDISHWND|TTF_SUBCLASS;ti.lpszText=b.tipText.data();
    SendMessageW(b.tip,TTM_UPDATETIPTEXTW,0,LPARAM(&ti));
}
void endGesture(bool commit){
    if(!gesture)return;
    int src=source,kind=gesture,to=dropTarget,item=heldItem;bool moved=boardDrag;
    gesture=0;heldItem=source=dropTarget=-1;boardDrag=false;
    if(GetCapture()==panels[src].hwnd)ReleaseCapture();
    if(kind==1||kind==2){
        if(!commit){pos(src)=startBox;placePanel(src);}
        else if(moved){save();requestMore();}
    }
    if(commit&&kind==3&&moved&&item>=0&&to>=0&&src!=to&&!mapped(src)&&!mapped(to))move(item,to);
    repaint(src);repaint(to);pending();
}
void boardMove(int j,POINT pt,int hitItem){
    auto& b=panels[j];
    if(!gesture){
        if(hitItem!=b.over){
            b.over=hitItem;boardTip(j,hitItem);repaint(j);
            TRACKMOUSEEVENT event{sizeof(event),TME_LEAVE,b.hwnd,0};TrackMouseEvent(&event);
        }
        return;
    }
    if(j!=source)return;
    int dx=bu(pt.x-startPt.x),dy=bu(pt.y-startPt.y);
    if(!boardDrag&&abs(dx)<4&&abs(dy)<4)return;
    boardDrag=true;auto& l=pos(j);
    if(gesture==1){
        l.x=startBox.x+dx;l.y=startBox.y+dy;
        for(int other=0;other<groupsCount();other++)if(other!=j){
            auto& r=pos(other);
            if(abs(l.x-r.x)<7)l.x=r.x;
            if(abs(l.y-r.y)<7)l.y=r.y;
            if(abs(l.x-r.x-r.w-12)<7)l.x=r.x+r.w+12;
            if(abs(l.y-r.y-boxH(other)-12)<7)l.y=r.y+boxH(other)+12;
        }
        placePanel(j);SetCursor(LoadCursor(nullptr,IDC_SIZEALL));
    }else if(gesture==2){
        if(heldItem!=-7)l.w=std::min(areaW()-l.x,std::max(168,startBox.w+dx));
        if(heldItem!=-6)l.h=std::min(areaH()-l.y,std::max(124,startBox.h+dy));
        placePanel(j);
    }else if(gesture==3){
        int to=panelAt(pt);
        if(to==j||mapped(to)||mapped(j))to=-1;
        if(to!=dropTarget){int old=dropTarget;dropTarget=to;repaint(old);repaint(to);}
        SetCursor(LoadCursor(nullptr,to>=0?IDC_HAND:IDC_NO));
    }
}
LRESULT panelEvent(int j,HWND h,UINT m,WPARAM w,LPARAM l){
    auto& b=panels[j];
    switch(m){
    case WM_ERASEBKGND:return 1;
    case WM_MOUSEACTIVATE:return MA_ACTIVATE;
    case WM_PAINT:{
        PAINTSTRUCT ps{};auto dc=BeginPaint(h,&ps);RECT rc{};GetClientRect(h,&rc);
        auto mem=CreateCompatibleDC(dc);auto bitmap=CreateCompatibleBitmap(dc,rc.right,rc.bottom);
        if(mem&&bitmap){
            auto old=SelectObject(mem,bitmap);drawBoard(j,mem);
            BitBlt(dc,0,0,rc.right,rc.bottom,mem,0,0,SRCCOPY);
            SelectObject(mem,old);
        }else drawBoard(j,dc);
        if(bitmap)DeleteObject(bitmap);if(mem)DeleteDC(mem);EndPaint(h,&ps);return 0;
    }
    case WM_MOUSEWHEEL:if(!gesture&&!pos(j).rolled)scrollPanel(j,GET_WHEEL_DELTA_WPARAM(w)>0?-1:1);return 0;
    case WM_MOUSELEAVE:b.over=-1;repaint(j);return 0;
    case WM_CAPTURECHANGED:if(source==j&&gesture)endGesture(false);return 0;
    case WM_SETCURSOR:{
        POINT p{};GetCursorPos(&p);ScreenToClient(h,&p);
        int z=tileHit(j,bu(p.x),bu(p.y));
        SetCursor(LoadCursor(nullptr,z==-5?IDC_SIZENWSE:z==-6?IDC_SIZEWE:z==-7?IDC_SIZENS:
            z==-4?IDC_SIZEALL:(z==-2||z==-3)?IDC_HAND:IDC_ARROW));return TRUE;
    }
    case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:case WM_LBUTTONUP:case WM_MOUSEMOVE:case WM_RBUTTONUP:{
        POINT pt{GET_X_LPARAM(l),GET_Y_LPARAM(l)};
        int z=tileHit(j,bu(pt.x),bu(pt.y));ClientToScreen(h,&pt);
        if(m==WM_MOUSEMOVE){boardMove(j,pt,z);return 0;}
        if(m==WM_LBUTTONUP){endGesture(true);return 0;}
        if(busy||editing||gesture||pressed)return 0;
        if(b.tip)SendMessageW(b.tip,TTM_POP,0,0);
        if(m==WM_RBUTTONUP){if(z>=0)menu(BItem+z);else regionMenu(j);return 0;}
        if(m==WM_LBUTTONDBLCLK){if(z==-4)toggleRoll(j);else if(z>=0)openPath(model.items[z].path);return 0;}
        if(z==-2){toggleRoll(j);return 0;}
        if(z==-3){regionMenu(j);return 0;}
        b.selected=z>=0?z:-1;repaint(j);
        int mode=z==-4?1:z<=-5?2:z>=0?3:0;
        if(mode){
            if(GetForegroundWindow()!=h)SetForegroundWindow(h);
            source=j;heldItem=z;gesture=mode;startBox=pos(j);startPt=pt;boardDrag=false;
            if(mode==1||mode==2)SetWindowPos(h,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);
            SetCapture(h);
        }return 0;
    }
    case WM_CLOSE:return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
