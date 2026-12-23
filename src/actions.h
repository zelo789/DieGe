// Included inside App. The panel expands around the same bottom right corner.
void fit(bool reset=false) {
    if(updating)return;
    updating=true;
    int count=group>=0&&!searching?int(model.filter(group).size()):0;
    // Keep search and multipage grids stable. A single page can use 1 to 4 rows.
    perPage=count>0&&count<=20?((count+4)/5)*5:15;
    POINT point={anchorX-2,anchorY-2};
    HMONITOR mon=(!positioned||reset)?MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY):MonitorFromPoint(point,MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{sizeof(mi)};GetMonitorInfoW(mon,&mi);RECT r=mi.rcWork;
    float normal=GetDpiForWindow(window)/96.f;
    scale=std::min({normal*(model.compact && home()?.78f:1.f),(r.right-r.left-8)/float(width),(r.bottom-r.top-8)/float(height())});
    if(!positioned||reset){
        anchorX=r.right-int(32*normal);anchorY=r.bottom-int(30*normal);positioned=true;
    }
    int x=std::clamp(anchorX-p(width),int(r.left),int(r.right)-p(width));
    int y=std::clamp(anchorY-p(height()),int(r.top),int(r.bottom)-p(height()));
    SetWindowPos(window,nullptr,x,y,p(width),p(height()),SWP_NOZORDER|SWP_NOACTIVATE);
    if(edit){
        Box b=editBox();int pad=(searching&&!editing)?35:12;
        auto f=ui::font(15,scale);
        SendMessageW(edit,WM_SETFONT,WPARAM(f),TRUE);
        if(editFont)DeleteObject(editFont);
        editFont=f;
        SetWindowPos(edit,nullptr,p(b.x+pad),p(b.y+7),p(b.w-pad-10),p(23),SWP_NOACTIVATE|SWP_NOZORDER);
    }
    updating=false;layout();requestMore();
}
void remember(){
    RECT r{};GetWindowRect(window,&r);
    anchorX=r.right;anchorY=r.bottom;model.x=anchorX;model.y=anchorY;
    save();
}
void hardRefresh(){resetCache=true;rescan();}
void rescan(){
    if(loading||busy||pressed||editing||gesture){queued=true;return;}
    if(resetCache){model.clearIcons();thumbnails.reset();resetCache=false;}
    queued=false;dirty=false;
    RemovePropW(window,L"DieGe.ReadyIconCount");
    model.scan();epoch++;fit();
    if(needsArrange){needsArrange=false;syncBoards(true);save();}
    if(boardInit){indexBoards();allPaint();}
    loadSome();markReady();
    if(model.unreadable||model.roots.empty())info(L"部分桌面目录不可用，请检查访问权限");
}
void requestMore(){
    if(!more&&model.items.size()>120){more=true;SetTimer(window,6,55,nullptr);}
}
void loadSome(){
    if(loading){more=true;return;}
    more=false;
    auto job=std::make_unique<Job>();
    job->hwnd=window;job->epoch=epoch;
    // Deliver preview icons first so the compact panel is usable right away.
    for(bool preview:{true,false})for(int j=0;j<int(model.groups.size());j++) {
        auto list=model.filter(j);
        for(size_t n=0;n<list.size();n++)if((n<4)==preview){
            int idx=list[n];auto& e=model.items[idx];if(e.icon)continue;
            if(n>=100){
                auto& b=panels[j];int col=cols(j);
                bool onBoard=inBoards&&int(n)>=b.first*col&&int(n)<(b.first+rows(j)+1)*col;
                bool inPopup=false;
                for(int q=page*perPage;q<std::min(int(visible.size()),(page+1)*perPage);q++)
                    if(visible[q]==idx)inPopup=true;
                if(!onBoard&&!inPopup)continue;
            }
            if((e.icon=thumbnails.get(e))!=nullptr)continue;
            job->indices.push_back(list[n]);job->list.push_back({e.path,e.directory});
        }
    }
    if(!job->list.empty()){
        auto ptr=job.release();
        loading=true;
        HANDLE thread=CreateThread(nullptr,0,loadWorker,ptr,0,nullptr);
        if(thread)CloseHandle(thread);
        else {loading=false;delete ptr;info(L"图标暂时无法载入，请按 F5 重试");}
    }
}
void pending(){
    if(queued&&!loading&&!busy&&!pressed&&!editing&&!gesture)PostMessageW(window,refreshMsg,0,0);
}
void endEdit(){
    editing=false;searching=false;editItem=-1;
    ShowWindow(edit,SW_HIDE);query.clear();toast.clear();SetFocus(window);
}
void openGroup(int j) {
    bool closeAfter=editing&&regionEditing;regionEditing=false;
    endEdit();group=j;page=0;fit();pending();
    if(closeAfter&&inBoards)ShowWindow(window,SW_HIDE);
}
void beginSearch() {
    if(editing)return;
    if(!searching) {
        searching=true;page=0;query.clear();toast.clear();fit();
        SendMessageW(edit,EM_SETLIMITTEXT,240,0);
        SendMessageW(edit,EM_SETCUEBANNER,TRUE,LPARAM(L"搜索整个桌面"));
        SetWindowTextW(edit,L"");ShowWindow(edit,SW_SHOW);
    }
    SetFocus(edit);SendMessageW(edit,EM_SETSEL,0,-1);
}
void beginName(int j,int item=-1) {
    if(j<0&&model.groups.size()>=maxGroups){info(L"最多 10 个分组，可右键修改已有分组");return;}
    endEdit();editing=true;editGroup=j;editItem=item;fit();
    SendMessageW(edit,EM_SETLIMITTEXT,12,0);
    SendMessageW(edit,EM_SETCUEBANNER,TRUE,LPARAM(j<0?L"输入新分组名称":L"输入分组名称"));
    SetWindowTextW(edit,j<0?L"":model.groups[j].name.c_str());
    ShowWindow(edit,SW_SHOW);SetFocus(edit);SendMessageW(edit,EM_SETSEL,0,-1);
}
void commitName(){
    wchar_t buf[64]{};GetWindowTextW(edit,buf,64);
    if(!model.rename(editGroup,buf)){info(L"请使用不重复的名称，最多 12 个字符");SetFocus(edit);return;}
    int j=editGroup<0?int(model.groups.size())-1:editGroup;
    if(editItem>=0)model.assign(model.items[editItem],j);
    bool added=editGroup<0;
    openGroup(-1);syncBoards(added);save();
}
void move(int idx,int j) {
    if(idx<0||idx>=int(model.items.size()))return;
    if(model.items[idx].mapped || mapped(j))return;
    model.assign(model.items[idx],j);fit();indexBoards();
    info(j<0?L"已恢复自动分类":L"已移入「"+model.groups[j].name+L"」");
    save();
}
void flip(int delta){
    if(!home()&&!editing&&page+delta>=0&&page+delta<pages){page+=delta;toast.clear();layout();requestMore();}
}
void front(){
    ShowWindow(window,SW_SHOWNORMAL);SetForegroundWindow(window);
    SetFocus(editing||searching?edit:window);
}
void hide(){
    if(!hotkey&&!installed){info(L"暂时无法缩到托盘");return;}
    openGroup(-1);ShowWindow(window,SW_HIDE);
}
void openPath(const S& path,bool select=false) {
    S file=path;
#ifdef DIEGE_TEST
    testLaunch=file;testSelect=select;return;
#endif
    if(select){
        auto pidl=ILCreateFromPathW(file.c_str());
        HRESULT hr=pidl?SHOpenFolderAndSelectItems(pidl,0,nullptr,0):E_FAIL;
        if(pidl)ILFree(pidl);
        if(FAILED(hr))info(L"无法在资源管理器中定位该项目");
        return;
    }
    if(GetFileAttributesW(file.c_str())==INVALID_FILE_ATTRIBUTES){
        info(L"项目已移动或无法访问，正在刷新");queued=true;PostMessageW(window,refreshMsg,0,0);return;
    }
    S parent=file.substr(0,file.rfind(L'\\'));
    SHELLEXECUTEINFOW ei{sizeof(ei)};ei.hwnd=window;ei.lpFile=file.c_str();
    ei.fMask=SEE_MASK_FLAG_NO_UI;ei.lpDirectory=parent.c_str();ei.nShow=SW_SHOWNORMAL;
    if(!ShellExecuteExW(&ei))info(L"无法打开，请检查快捷方式或默认应用");
    else if(IsWindowVisible(window)){openGroup(-1);if(inBoards)ShowWindow(window,SW_HIDE);}
}
void activate(int code){
    if(code>=BItem){openPath(model.items[code-BItem].path);return;}
    if(code>=BGroup){openGroup(code-BGroup);return;}
    switch(code){
    case BBack:openGroup(-1);break;
    case BSearch:beginSearch();break;
    case BAdd:beginName(-1);break;
    case BMenu:menu(0);break;
    case BHide:hide();break;
    case BPrev:flip(-1);break;
    case BNext:flip(1);break;
    case BConfirm:commitName();break;
    case BCancel:openGroup(-1);break;
    }
}
void installTray() {
    tray.cbSize=sizeof(tray);tray.hWnd=window;tray.uID=1;
    tray.uFlags=NIF_MESSAGE|NIF_ICON|NIF_TIP;tray.uCallbackMessage=trayMsg;tray.hIcon=logo;
    lstrcpynW(tray.szTip,hotkey?L"叠格桌面  ·  Ctrl + Alt + 空格":appName,128);
    installed=Shell_NotifyIconW(NIM_ADD,&tray)!=FALSE;
}
void action(int cmd,int idx,int j){
    if(cmd>=MSet&&idx>=0){move(idx,cmd-MSet);return;}
    switch(cmd){
    case MShow:front();break;
    case MHome:openGroup(-1);front();break;
    case MSearch:front();beginSearch();break;
    case MRefresh:hardRefresh();info(L"已刷新桌面");break;
    case MNew:case MRename:case MNewMove:
        if(!IsWindowVisible(window)){front();regionEditing=true;}
        beginName(cmd==MRename?j:-1,cmd==MNewMove?idx:-1);break;
    case MHide:hide();break;
    case MTop:
        model.top=!model.top;SetWindowPos(window,model.top?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE);save();break;
    case MCompact:model.compact=!model.compact;openGroup(-1);save();break;
    case MResetPos:openGroup(-1);fit(true);remember();front();break;
    case MRemove:
        if(j>=5&&MessageBoxW(window,mapped(j)?L"解除文件夹映射？文件夹和内容保持原位。":L"移除此分组后，组内项目会恢复自动分类。所有文件保持原位。",L"移除分组",MB_OKCANCEL|MB_ICONQUESTION)==IDOK){
            epoch++;model.removeGroup(j);openGroup(-1);syncBoards(false);save();resetWatches();queued=true;pending();
        }break;
    case MAuto:move(idx,-1);break;
    case MReveal:openPath(model.items[idx].path,true);break;
    case MOpen:openPath(model.items[idx].path);break;
    case MDesktop:if(!model.roots.empty())openPath(model.roots[0]);break;
    case SWITCH:boardMode(!inBoards);break;
    case ORGANIZE:alignBoxes();break;
    case MOUNT:chooseMount();break;
    case BRING:wakeBoards(true);break;
    case MYPC:case BIN:{
        PIDLIST_ABSOLUTE pidl=nullptr;
        if(SUCCEEDED(SHGetSpecialFolderLocation(window,cmd==BIN?CSIDL_BITBUCKET:CSIDL_DRIVES,&pidl))){
            SHELLEXECUTEINFOW ei{sizeof(ei)};ei.hwnd=window;ei.fMask=SEE_MASK_IDLIST;
            ei.lpIDList=pidl;ei.nShow=SW_SHOWNORMAL;ShellExecuteExW(&ei);
            CoTaskMemFree(pidl);
        }break;
    }
    case MAbout:
        MessageBoxW(window,(S(L"叠格桌面   2.0.1\n\n桌面格子里双击打开，拖图标可跨格子改组。拖标题移动，双击标题折叠，拖右下角调整大小。右键空白处或点击 ··· 管理格子。\n\n桌面分区模式会临时收起 Windows 原图标。托盘右键恢复原桌面，或退出叠格。\n\n")+(hotkey?L"Ctrl + Alt + 空格   显示或收起快捷面板\n":L"请单击托盘图标调出快捷面板\n")+L"Ctrl + F   在面板中搜索\nF5   刷新桌面\n\n所有文件保留原位，配置保存在 %LOCALAPPDATA%\\DieGe。").c_str(),appName,MB_OK|MB_ICONINFORMATION);break;
    case MExit:PostMessageW(window,WM_CLOSE,0,0);break;
    }
}
void menu(int code,bool fromTray=false) {
    if(busy||dragging||pressed||gesture||(editing&&!fromTray))return;
    busy=true;hideTip();
    int idx=code>=BItem?code-BItem:-1,j=(code>=BGroup&&code<BItem)?code-BGroup:-1;
    HMENU m=CreatePopupMenu();
    auto add=[m](int cmd,const S& label,bool flag=false,bool enabled=true){
        AppendMenuW(m,MF_STRING|(flag?MF_CHECKED:0)|(enabled?0:MF_GRAYED),cmd,label.c_str());};
    auto sep=[m](){AppendMenuW(m,MF_SEPARATOR,0,nullptr);};
    if(idx>=0) {
        auto& item=model.items[idx];
        add(MOpen,L"打开");add(MReveal,L"在文件夹中显示");sep();
        if(!item.mapped){
        for(int i=0;i<int(model.groups.size());i++)if(!mapped(i))
            add(MSet+i,L"移入  "+model.groups[i].name,model.groups[i].id==item.group);
        add(MNewMove,L"移入新分组…",false,model.groups.size()<maxGroups);
        sep();add(MAuto,L"恢复自动分类",!model.manual.count(item.path));
        }
    }else if(j>=0) {
        add(MRename,L"重命名分组…");
        if(j>=5)add(MRemove,L"移除分组…");
        add(MNew,L"新建分组…",false,model.groups.size()<maxGroups);
    }else{
        add(SWITCH,inBoards?L"恢复原桌面图标":L"启用桌面分区");
        if(inBoards){add(BRING,L"显示全部格子");add(ORGANIZE,L"一键重新排布格子");}
        add(MOUNT,L"映射文件夹…",false,model.groups.size()<maxGroups);
        sep();if(fromTray)add(MShow,L"显示面板");
        if(!home()||fromTray)add(MHome,L"返回全部分组");
        add(MSearch,L"搜索桌面\tCtrl+F");add(MRefresh,L"刷新\tF5");
        add(MDesktop,L"打开桌面目录");add(MYPC,L"此电脑");add(BIN,L"回收站");sep();
        add(MCompact,L"小号分组",model.compact);add(MTop,L"窗口置顶",model.top);
        add(MResetPos,L"面板回到屏幕右下角");sep();
        add(MAbout,L"使用说明");if(!fromTray)add(MHide,hotkey?L"收到托盘\tCtrl+Alt+空格":L"收到托盘");
        add(MExit,L"退出叠格并恢复桌面");
    }
    POINT pt{};GetCursorPos(&pt);
    int panel=inBoards?panelAt(pt):-1;
    HWND owner=panel>=0?panels[panel].hwnd:window;
    SetForegroundWindow(owner);
    int cmd=TrackPopupMenu(m,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,pt.x,pt.y,0,owner,nullptr);
    DestroyMenu(m);PostMessageW(owner,WM_NULL,0,0);
    if(cmd)action(cmd,idx,j);
    busy=false;pending();
}
