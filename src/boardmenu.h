void resetWatches(){
    for(DWORD i=0;i<watchCount;i++)FindCloseChangeNotification(watches[i]);
    watchCount=0;
    for(auto& root:model.watchPaths()){
        if(watchCount>=maxGroups+2)break;
        HANDLE h=FindFirstChangeNotificationW(root.c_str(),FALSE,FILE_NOTIFY_CHANGE_FILE_NAME|FILE_NOTIFY_CHANGE_DIR_NAME|FILE_NOTIFY_CHANGE_ATTRIBUTES);
        if(h!=INVALID_HANDLE_VALUE)watches[watchCount++]=h;
    }
}
bool attachFolder(S root){
    if(!model.canMount(root)||groupsCount()>=maxGroups)return false;
    root=Model::mountPath(root);
    auto attrs=GetFileAttributesW(root.c_str());
    if(attrs==INVALID_FILE_ATTRIBUTES||!(attrs&FILE_ATTRIBUTE_DIRECTORY)||GetDriveTypeW(root.substr(0,3).c_str())==DRIVE_REMOTE)return false;
    S label=trim(PathFindFileNameW(root.c_str()));
    if(label.empty())label=root.substr(0,1)+L" 盘";
    if(label.size()>10){label.resize(10);if(IS_HIGH_SURROGATE(label.back()))label.pop_back();}
    bool ok=model.rename(-1,label);
    for(int i=2;!ok&&i<20;i++)ok=model.rename(-1,label+to_wstring(i));
    if(!ok)return false;
    model.mounts[model.groups.back().id]=root;
    resetWatches();openGroup(-1);
    needsArrange=true;queued=true;pending();save();return true;
}
void chooseMount(){
    IFileOpenDialog* dialog=nullptr;
    if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dialog))))return;
    FILEOPENDIALOGOPTIONS options{};
    dialog->GetOptions(&options);dialog->SetOptions(options|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|FOS_DONTADDTORECENT);
    dialog->SetTitle(L"选择映射到桌面的文件夹");dialog->SetOkButtonLabel(L"映射此文件夹");
    if(SUCCEEDED(dialog->Show(window))){
        IShellItem* it=nullptr;
        if(SUCCEEDED(dialog->GetResult(&it))){
            PWSTR path=nullptr;
            if(SUCCEEDED(it->GetDisplayName(SIGDN_FILESYSPATH,&path))){
                if(!attachFolder(path))MessageBoxW(window,L"请选择未映射的本地文件夹。最多保留 10 个格子。",appName,MB_ICONINFORMATION);
                CoTaskMemFree(path);
            }
            it->Release();
        }
    }
    dialog->Release();
}
bool needsArrange=false;
void regionMenu(int j){
    if(busy||gesture||editing)return;
    busy=true;auto m=CreatePopupMenu();
    auto add=[&](int cmd,const wchar_t* label,bool enabled=true){
        AppendMenuW(m,MF_STRING|(enabled?0:MF_GRAYED),cmd,label);};
    auto sep=[&](){AppendMenuW(m,MF_SEPARATOR,0,0);};
    add(ROLL,pos(j).rolled?L"展开格子":L"收起格子");add(MRename,L"重命名…");
    if(mapped(j))add(OPENROOT,L"打开映射目录");
    if(j>=5)add(MRemove,mapped(j)?L"解除映射…":L"移除格子…");
    HMENU colors=CreatePopupMenu();
    const wchar_t* styles[]={L"夜雾",L"海蓝",L"松绿",L"藤紫",L"栗棕",L"石墨"};
    for(int i=0;i<6;i++)AppendMenuW(colors,MF_STRING|(pos(j).tone==i?MF_CHECKED:0),TONES+i,styles[i]);
    AppendMenuW(m,MF_POPUP,UINT_PTR(colors),L"格子颜色");
    auto opacity=CreatePopupMenu();
    for(int k=0;k<3;k++)AppendMenuW(opacity,MF_STRING|(model.alpha==(k==0?175:k==1?225:255)?MF_CHECKED:0),ALPHA1+k,
        k==0?L"通透":k==1?L"标准":L"不透明");
    AppendMenuW(m,MF_POPUP,UINT_PTR(opacity),L"全部格子透明度");sep();
    add(MNew,L"新建格子…",groupsCount()<maxGroups);
    add(MOUNT,L"映射文件夹…",groupsCount()<maxGroups);
    add(ORGANIZE,L"一键重新排布");add(ALLROLL,L"全部折叠");add(ALLOPEN,L"全部展开");sep();
    add(MSearch,L"搜索桌面…");add(MRefresh,L"刷新");add(MShow,L"显示快捷面板");
    add(SWITCH,L"恢复原桌面图标");add(MAbout,L"使用说明");add(MExit,L"退出叠格并恢复桌面");
    POINT pt{};GetCursorPos(&pt);SetForegroundWindow(panels[j].hwnd);
    int cmd=TrackPopupMenu(m,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,pt.x,pt.y,0,panels[j].hwnd,nullptr);
    DestroyMenu(m);PostMessageW(window,WM_NULL,0,0);
    if(cmd==ROLL)toggleRoll(j);
    else if(cmd>=TONES&&cmd<TONES+6){pos(j).tone=cmd-TONES;repaint(j);save();}
    else if(cmd>=ALPHA1&&cmd<=ALPHA3){
        model.alpha=cmd==ALPHA1?175:cmd==ALPHA2?225:255;
        for(int k=0;k<groupsCount();k++)alphaBoard(k);save();
    }else if(cmd==ALLOPEN||cmd==ALLROLL){
        for(int k=0;k<groupsCount();k++){pos(k).rolled=cmd==ALLROLL;placePanel(k);}save();
    }else if(cmd==OPENROOT)openPath(model.mounts[model.groups[j].id]);
    else if(cmd)action(cmd,-1,j);
    busy=false;pending();
}
