// Built into Verify.exe only. All images come from off-screen rendering of
// generated fixture data. No desktop capture, system icons or launch targets.
#include <iterator>
enum class Glyph { Pad, Dice, Star, Flag, Spark, Wave, Bot, Layers, Page, Folder,
                   Calendar, Clock, Music, Camera, Console, Mail, Note, Chat };
struct Sample { const wchar_t* filename; Glyph glyph; int tint; };
static constexpr Sample demo[]={
    {L"漫游星球.url",Glyph::Pad,0x7652dd},{L"方块奇旅.lnk",Glyph::Dice,0xe5663d},
    {L"星光峡谷.lnk",Glyph::Star,0x2477e9},{L"云端赛道.lnk",Glyph::Flag,0x08a28b},
    {L"Bloom AI.lnk",Glyph::Spark,0x058d72},{L"Echo AI.lnk",Glyph::Wave,0x4c63dc},
    {L"Milo AI.lnk",Glyph::Bot,0xda5f88},{L"Nova AI.lnk",Glyph::Layers,0x0685ac},
    {L"计划.md",Glyph::Page,0x2979db},{L"清单.txt",Glyph::Page,0x11856f},
    {L"手册.pdf",Glyph::Page,0xe45256},{L"预算.csv",Glyph::Page,0x216bb1},
    {L"产品设计",Glyph::Folder,0xf7ac33},{L"工作记录",Glyph::Folder,0xf7ac33},
    {L"旅行照片",Glyph::Folder,0xf7ac33},{L"每周归档",Glyph::Folder,0xf7ac33},
    {L"摄影素材",Glyph::Folder,0xf7ac33},{L"学习笔记",Glyph::Folder,0xf7ac33},
    {L"阅读收藏",Glyph::Folder,0xf7ac33},{L"项目文档",Glyph::Folder,0xf7ac33},
    {L"日历.lnk",Glyph::Calendar,0xe6525c},{L"时钟.lnk",Glyph::Clock,0x3f72da},
    {L"音乐.lnk",Glyph::Music,0xad4ccc},{L"相机.lnk",Glyph::Camera,0x138cad},
    {L"终端.lnk",Glyph::Console,0x475e81},{L"邮件.lnk",Glyph::Mail,0x196be5},
    {L"便笺.lnk",Glyph::Note,0xde8823},{L"消息.lnk",Glyph::Chat,0x179f74}
};
static IconCache::Frame demoFrame(const Sample& sample){
    using namespace Gdiplus;
    IconCache::Frame frame{};
    constexpr int n=IconCache::N;
    Bitmap image(n,n,n*4,PixelFormat32bppPARGB,reinterpret_cast<BYTE*>(frame.p));
    Graphics g(&image);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    const auto tint=ui::color(sample.tint),white=ui::color(0xffffff);
    Color bright(255,(tint.GetR()*2+255)/3,(tint.GetG()*2+255)/3,(tint.GetB()*2+255)/3);
    LinearGradientBrush tile(Point(6,0),Point(30,46),bright,tint);
    SolidBrush ink(white),accent(tint);
    Pen pen(white,3.2f);pen.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
    auto rect=[&](Brush& brush,int x,int y,int w,int h,int r){
        GraphicsPath p;int d=2*r;
        p.AddArc(x,y,d,d,180,90);p.AddArc(x+w-d,y,d,d,270,90);
        p.AddArc(x+w-d,y+h-d,d,d,0,90);p.AddArc(x,y+h-d,d,d,90,90);
        p.CloseFigure();g.FillPath(&brush,&p);
    };
    auto line=[&](int x,int y,int u,int v){g.DrawLine(&pen,x,y,u,v);};
    auto spot=[&](int x,int y,int r){g.FillEllipse(&accent,x-r,y-r,2*r,2*r);};
    if(sample.glyph!=Glyph::Folder&&sample.glyph!=Glyph::Page)rect(tile,1,1,46,46,12);
    switch(sample.glyph){
    case Glyph::Pad:
        rect(ink,8,14,32,20,9);
        rect(accent,13,22,10,4,2);rect(accent,16,19,4,10,2);spot(29,26,2);spot(33,22,2);break;
    case Glyph::Dice:
        rect(ink,11,11,26,26,6);spot(24,24,3);spot(17,17,3);spot(31,31,3);break;
    case Glyph::Star:{
        Point pts[]={{24,7},{29,18},{41,19},{32,28},{35,40},{24,34},{13,40},{16,28},{7,19},{19,18}};
        g.FillPolygon(&ink,pts,10);break;}
    case Glyph::Flag:
        line(13,11,13,37);for(int i=0;i<4;i++)for(int j=0;j<3;j++)
            if((i+j)%2==0)g.FillRectangle(&ink,14+i*6,11+j*6,6,6);
        break;
    case Glyph::Spark:{
        Point pts[]={{22,8},{26,21},{39,25},{26,29},{22,42},{18,29},{5,25},{18,21}};
        g.FillPolygon(&ink,pts,8);line(35,9,35,17);line(31,13,39,13);break;}
    case Glyph::Wave:
        line(10,21,10,27);line(17,15,17,33);line(24,9,24,39);
        line(31,18,31,30);line(38,21,38,27);break;
    case Glyph::Bot:
        line(24,10,24,17);rect(ink,9,15,30,21,7);
        rect(accent,15,21,5,9,2);rect(accent,28,21,5,9,2);break;
    case Glyph::Layers:
        for(int y:{10,18,26}){line(11,y+5,24,y+12);line(24,y+12,37,y+5);}
        line(11,15,24,8);line(24,8,37,15);break;
    case Glyph::Page:
        rect(ink,7,2,34,44,5);rect(tile,7,2,34,13,4);
        for(int i=0;i<3;i++)rect(accent,13,21+i*7,i==2?14:22,3,1);
        break;
    case Glyph::Folder:{
        SolidBrush paper(ui::color(0xffefb7));rect(accent,1,7,21,14,4);
        rect(accent,1,12,46,29,4);rect(paper,4,15,40,16,3);
        rect(tile,1,18,46,24,4);break;}
    case Glyph::Calendar:
        rect(ink,10,13,28,24,4);rect(accent,10,19,28,3,1);
        line(17,10,17,15);line(31,10,31,15);spot(18,29,3);spot(28,29,3);break;
    case Glyph::Clock:
        g.DrawEllipse(&pen,10,10,28,28);line(24,15,24,24);line(24,24,30,28);break;
    case Glyph::Music:
        line(18,32,18,15);line(18,15,34,11);line(34,11,34,28);
        g.FillEllipse(&ink,9,28,11,9);g.FillEllipse(&ink,25,24,11,9);break;
    case Glyph::Camera:
        rect(ink,8,15,32,21,5);rect(ink,17,10,14,12,4);spot(24,25,7);
        g.FillEllipse(&ink,20,21,8,8);break;
    case Glyph::Console:
        line(11,15,20,24);line(20,24,11,33);line(24,33,36,33);break;
    case Glyph::Mail:{
        rect(ink,8,13,32,22,4);Pen stripe(tint,3.f);
        g.DrawLine(&stripe,8,15,24,26);g.DrawLine(&stripe,24,26,40,15);break;}
    case Glyph::Note:
        rect(ink,12,9,24,30,4);for(int y:{16,22,28})rect(accent,16,y,16,3,1);break;
    case Glyph::Chat:
        rect(ink,9,11,30,23,9);line(16,30,14,38);line(14,38,24,30);
        spot(17,22,2);spot(24,22,2);spot(31,22,2);break;
    }
    g.Flush(FlushIntentionSync);
    return frame;
}
static S fixture;
static bool prepareDemo(){
    wchar_t cwd[2048]{};
    DWORD length=GetCurrentDirectoryW(2048,cwd);
    if(!length||length>=2048)return false;
    fixture=S(cwd)+L"\\fixture-"+to_wstring(GetCurrentProcessId())+L"-"+to_wstring(GetTickCount64());
    S root=fixture+L"\\demo";
    if(!CreateDirectoryW(fixture.c_str(),nullptr)||!CreateDirectoryW(root.c_str(),nullptr))return false;
    auto& m=app.model;
    m.roots={root};m.config=fixture+L"\\layout.txt";
    for(auto& sample:demo){
        S path=root+L"\\"+sample.filename;
        if(sample.glyph==Glyph::Folder){
            if(!CreateDirectoryW(path.c_str(),nullptr))return false;
        }else{
            HANDLE file=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(file==INVALID_HANDLE_VALUE)return false;
            CloseHandle(file);
        }
        if(sample.glyph<=Glyph::Flag)m.manual[path]=L"games";
    }
    m.scan();
    if(m.items.size()!=sizeof(demo)/sizeof(demo[0]))return false;
    for(auto& e:m.items){
        auto it=std::find_if(std::begin(demo),std::end(demo),[&](const Sample& s){
            return e.path==root+L"\\"+s.filename;
        });
        if(it==std::end(demo))return false;
        app.thumbnails.frames.emplace(IconCache::key(e),demoFrame(*it));
    }
    return true;
}
static bool capture(const wchar_t* name) {
    HDC screen=GetDC(nullptr),dc=CreateCompatibleDC(screen);
    RECT r{};GetClientRect(app.window,&r);
    HBITMAP bm=CreateCompatibleBitmap(screen,r.right,r.bottom);
    HGDIOBJ old=SelectObject(dc,bm);
    app.paint(dc);SelectObject(dc,old);
    bool ok;
    {
        Gdiplus::Bitmap out(bm,nullptr);
        CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
        ok=out.Save(name,&png,nullptr)==Gdiplus::Ok;
    }
    DeleteObject(bm);DeleteDC(dc);ReleaseDC(nullptr,screen);
    return ok;
}
static bool boardShot(const wchar_t* name,int limit) {
    int left=app.areaW(),top=app.areaH(),bottom=0,right=0;
    for(int j=0;j<limit;j++){
        auto l=app.pos(j);left=std::min(left,l.x);top=std::min(top,l.y);
        right=std::max(right,l.x+l.w);bottom=std::max(bottom,l.y+l.h);
    }
    HDC screen=GetDC(nullptr),dc=CreateCompatibleDC(screen),tile=CreateCompatibleDC(screen);
    int W=app.bp(right-left+24),H=app.bp(bottom-top+24);
    auto canvas=CreateCompatibleBitmap(screen,W,H);auto orig=SelectObject(dc,canvas);
    RECT area{0,0,W,H};auto brush=CreateSolidBrush(ui::rgb(0xd8e4f5));
    FillRect(dc,&area,brush);DeleteObject(brush);
    for(int j=0;j<limit;j++){
        auto l=app.pos(j);
        int w=app.bp(l.w),h=app.bp(l.h);
        int x=app.bp(l.x-left+12),y=app.bp(l.y-top+12);
        HBITMAP bm=CreateCompatibleBitmap(screen,w,h);auto previous=SelectObject(tile,bm);
        app.drawBoard(j,tile);
        auto clip=CreateRoundRectRgn(x,y,x+w+1,y+h+1,app.bp(19),app.bp(19));
        SelectClipRgn(dc,clip);
        BLENDFUNCTION blend{AC_SRC_OVER,0,BYTE(app.model.alpha),0};
        GdiAlphaBlend(dc,x,y,w,h,tile,0,0,w,h,blend);
        SelectClipRgn(dc,nullptr);DeleteObject(clip);
        SelectObject(tile,previous);DeleteObject(bm);
    }
    SelectObject(dc,orig);bool ok;
    {
        Gdiplus::Bitmap out(canvas,nullptr);
        CLSID png{0x557cf406,0x1a04,0x11d3,{0x9a,0x73,0,0,0xf8,0x1e,0xf3,0x2e}};
        ok=out.Save(name,&png,nullptr)==Gdiplus::Ok;
    }
    DeleteObject(canvas);DeleteDC(dc);DeleteDC(tile);ReleaseDC(nullptr,screen);return ok;
}
static bool settled() {
    auto start=GetTickCount64();
    while((app.loading||app.queued)&&GetTickCount64()-start<30000)app.tick(50);
    return !app.loading&&!app.queued;
}
static int verify(){
    // Round-trip the generated in-memory icons through the real cache.
    app.thumbnails.reset();
    for(auto& e:app.model.items)if(e.icon)app.thumbnails.add(e);
    app.thumbnails.flush();
    int tests=0,failed=0;
    auto check=[&](bool ok,const char* name){tests++;if(!ok){printf("FAILED %s\n",name);failed++;}fflush(stdout);};
    auto click=[&](Box b){app.down(b.mx(),b.my());app.up(b.mx(),b.my());};
    check(settled(),"icons ready");
    if(app.loading)return 10;
    auto& m=app.model;
    int count=0;
    for(auto& e:m.items)count+=e.icon?1:0;
    printf("Desktop %zu total, %d icons, %.2f scale, %lu watches\n",m.items.size(),count,app.scale,app.watchCount);
    int n=0;
    for(size_t i=0;i<m.groups.size();i++){
        auto list=m.filter(int(i));n+=int(list.size());
        printf("group[%zu] = %zu\n",i,list.size());
    }
    check(n==int(m.items.size()),"integrity");
    check(count==n,"icon coverage");
    check(m.filter(0).size()==4&&m.filter(1).size()==4&&m.filter(2).size()==4&&
          m.filter(3).size()==8&&m.filter(4).size()==8,"sample grouping");
    check(capture(L"home.png"),"home screenshot");
    click(app.groupBox(1));
    check(app.group==1,"open group");
    check(capture(L"agent.png"),"agent screenshot");
    app.openGroup(2);check(capture(L"files.png"),"files screenshot");
    app.openGroup(0);check(capture(L"games.png"),"games screenshot");
    app.openGroup(-1);
    app.action(MCompact,-1,-1);
    check(capture(L"small.png"),"compact screenshot");
    app.action(MCompact,-1,-1);

    app.boardMode(true,false);
    int shown=0;
    for(int j=0;j<app.groupsCount();j++){
        auto& b=app.panels[j];
        auto& l=app.pos(j);
        shown+=std::min(int(b.entries.size()),app.rows(j)*app.cols(j));
        check(IsWindow(b.hwnd)&&l.w>=168&&l.h>=124,"created native grid");
        check(l.x>=0&&l.y>=0&&l.x+l.w<=app.areaW()&&l.y+l.h<=app.areaH(),"grid in work area");
    }
    printf("Grid viewport %dx%d, %d visible of %zu\n",app.areaW(),app.areaH(),shown,m.items.size());
    // Standardize the preview viewport across runners, after testing the
    // machine's own work area. Draw the normal panel renderer at 2x.
    app.unit=2.f;app.workArea={0,0,2600,920};
    auto preview=board::arrange(app.areaW(),app.areaH(),{4,4,4,8,8});
    for(int j=0;j<app.groupsCount();j++){
        auto b=preview[j];app.pos(j)={b.x,b.y,b.w,b.h,0,0};
    }
    check(boardShot(L"regions.png",5),"five real grids drawn");
    check(boardShot(L"pair.png",2),"game and agent preview");
    IconCache probe;probe.start(m.config);
    int restoredIcons=0;
    for(auto& e:m.items){
        if(auto icon=probe.get(e)){DestroyIcon(e.icon);e.icon=icon;restoredIcons++;}
    }
    printf("Cache hit %d / %zu, unique %zu\n",restoredIcons,m.items.size(),probe.frames.size());
    check(restoredIcons==int(m.items.size()),"demo icons restored from cache");
    check(boardShot(L"cached.png",5),"cache image");
    app.arrangeBoards(true);
    auto startCache=GetTickCount64();app.rescan();check(!app.loading,"no extraction for unchanged icons");
    printf("Warm rescan %llu ms\n",(unsigned long long)(GetTickCount64()-startCache));
    app.inBoards=false;

    m.manual.clear();
    S testRoot=fixture+L"\\changes";
    if(!CreateDirectoryW(testRoot.c_str(),nullptr))return 11;
    auto touch=[&](S name,const char *content=""){
        HANDLE h=CreateFileW((testRoot+L"\\"+name).c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(h==INVALID_HANDLE_VALUE)return false;
        DWORD done;WriteFile(h,content,DWORD(strlen(content)),&done,nullptr);CloseHandle(h);return true;
    };
    for(DWORD j=0;j<app.watchCount;j++)FindCloseChangeNotification(app.watches[j]);
    app.watchCount=0;
    touch(L"AGENTS.md");touch(L"~$skip.docx");touch(L"desktop.ini");
    touch(L"TestGame.url","[InternetShortcut]\r\nURL=steam://rungameid/123\r\n");
    CreateDirectoryW((testRoot+L"\\演示Agent").c_str(),nullptr);
    for(int i=0;i<32;i++)touch(to_wstring(i)+L".txt");
    m.roots={testRoot};
    app.watches[0]=FindFirstChangeNotificationW(testRoot.c_str(),FALSE,FILE_NOTIFY_CHANGE_FILE_NAME);
    if(app.watches[0]!=INVALID_HANDLE_VALUE)app.watchCount=1;
    app.rescan();check(settled(),"test scan");
    check(m.items.size()==35&&m.filter(0).size()==1&&m.filter(1).size()==1&&m.filter(2).size()==33,"fixture classification");
    click(app.groupBox(2));check(app.pages==3,"pagination");
    app.flip(1);app.flip(1);app.flip(1);check(app.page==2,"page bounds");
    app.flip(-1);check(app.page==1,"previous page");
    check((GetClassLongPtrW(app.window,GCL_STYLE)&CS_DBLCLKS)!=0,"Windows double click recognition");
    auto first=app.itemBox(0);
    LPARAM pos=MAKELPARAM(app.p(first.mx()),app.p(first.my()));
    SendMessageW(app.window,WM_LBUTTONDBLCLK,MK_LBUTTON,pos);
    SendMessageW(app.window,WM_LBUTTONUP,0,pos);
    check(app.testLaunch.empty(),"ignore second click on relocated item");
    app.beginSearch();app.key(VK_RETURN);
    SetWindowTextW(app.edit,L"   ");app.key(VK_RETURN);
    check(app.testLaunch.empty(),"empty search does not open items");
    SetWindowTextW(app.edit,L"agents.MD");
    check(app.visible.size()==1,"case insensitive search");
    if(app.visible.empty())return 12;
    int idx=app.visible[0];S path=m.items[idx].path;
    click(app.itemBox(0));check(!app.testSelect&&app.testLaunch==path,"launch path (stub)");
    app.action(MReveal,idx,-1);check(app.testSelect&&app.testLaunch==path,"locate path (stub)");
    app.beginName(-1);SetWindowTextW(app.edit,L"收藏");app.commitName();
    check(m.index(L"c1")==5,"create group");
    check(!m.rename(-1,L"收藏")&&!m.rename(-1,L"  "),"reject duplicate and blank");
    app.beginSearch();SetWindowTextW(app.edit,L"AGENTS.md");
    auto at=app.itemBox(0),target=app.groupBox(5);
    app.down(at.mx(),at.my());app.mouseMove(target.mx(),target.my());app.up(target.mx(),target.my());
    check(m.filter(5).size()==1&&m.items[idx].group==L"c1","drag and drop");
    app.beginName(5);SetWindowTextW(app.edit,L"常用");app.commitName();
    check(m.groups[5].name==L"常用","rename");
    Model restored;restored.config=m.config;restored.roots=m.roots;restored.read();restored.scan();
    check(restored.groups.size()==6&&restored.groups[5].name==L"常用"&&restored.filter(5).size()==1,"saved layout reload");
    app.move(idx,-1);check(m.filter(5).empty()&&m.manual.empty(),"restore automatic grouping");
    app.move(idx,5);m.removeGroup(5);app.openGroup(-1);
    check(m.groups.size()==5&&m.manual.empty()&&m.items[idx].group==L"files","remove virtual group");
    check(GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES,"original retained");
    check(touch(L"fresh.pdf"),"add fixture");
    auto start=GetTickCount64();
    while(GetTickCount64()-start<6000&&m.items.size()!=36)app.tick(100);
    check(m.items.size()==36&&settled(),"automatic refresh on add");
    MoveFileW((testRoot+L"\\fresh.pdf").c_str(),(testRoot+L"\\fresh2.pdf").c_str());
    start=GetTickCount64();
    while(GetTickCount64()-start<6000&&m.filter(-1,L"fresh2").empty())app.tick(100);
    check(!m.filter(-1,L"fresh2").empty()&&settled(),"automatic refresh on rename");
    DWORD gdi=GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS);
    for(int i=0;i<30;i++){app.openGroup(i%5);app.openGroup(-1);}
    auto delta=long(GetGuiResources(GetCurrentProcess(),GR_GDIOBJECTS))-long(gdi);
    printf("GDI change across 60 panel switches = %ld\n",delta);
    check(delta<4,"GDI stability");
    app.inBoards=true;app.syncBoards(true);
    // Hidden same-process windows reproduce the relative Z order without
    // switching the user's desktop or changing other applications.
    {
        auto helper=[](){
            return CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",nullptr,WS_POPUP,
                0,0,2,2,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        };
        HWND mockShell=helper(),mockApp=helper();
        constexpr UINT flags=SWP_NOACTIVATE|SWP_NOSIZE|SWP_NOMOVE|SWP_NOOWNERZORDER;
        auto position=[](HWND h){
            int n=0;
            while(h&&n<20000){h=GetWindow(h,GW_HWNDPREV);++n;}
            return n;
        };
        SetWindowPos(mockShell,HWND_TOP,0,0,0,0,flags);
        SetWindowPos(mockApp,HWND_TOP,0,0,0,0,flags);
        check(app.repairStack(mockShell),"covered grids repaired");
        int top=position(mockApp),bottom=position(mockShell);
        for(int j=0;j<app.groupsCount();++j){
            auto grid=app.panels[j].hwnd;
            int at=position(grid);
            check(top<at&&at<bottom&&!(GetWindowLongPtrW(grid,GWL_EXSTYLE)&WS_EX_TOPMOST),
                  "each grid between desktop and normal application");
        }
        check(!app.repairStack(mockShell),"unchanged stack is a no-op");
        SetWindowPos(mockShell,mockApp,0,0,0,0,flags);
        check(app.repairStack(mockShell),"delayed second desktop raise");
        app.stackPanels(HWND_BOTTOM);
        check(position(mockShell)<position(app.panels[0].hwnd),"leaving desktop restores normal stack");
        DestroyWindow(mockApp);DestroyWindow(mockShell);
    }
    auto h0=app.panels[0].hwnd;
    auto send=[&](HWND h,UINT msg,int x,int y){SendMessageW(h,msg,0,MAKELPARAM(app.bp(x),app.bp(y)));};
    send(h0,WM_LBUTTONDBLCLK,32,15);check(app.pos(0).rolled,"double click title collapse");
    send(h0,WM_LBUTTONDBLCLK,32,15);check(!app.pos(0).rolled,"double click title expand");
    auto before=app.pos(0);
    send(h0,WM_LBUTTONDOWN,40,12);send(h0,WM_MOUSEMOVE,20,36);send(h0,WM_LBUTTONUP,20,36);
    check(app.pos(0).x!=before.x||app.pos(0).y!=before.y,"move grid window");
    app.pos(0).x=8;app.pos(0).y=8;app.placePanel(0);
    int x=app.pos(0).w-4,y=app.pos(0).h-4;
    send(h0,WM_LBUTTONDOWN,x,y);send(h0,WM_MOUSEMOVE,x+76,y+78);send(h0,WM_LBUTTONUP,x+76,y+78);
    check(app.pos(0).w>=before.w+75&&app.pos(0).h>=before.h+77,"resize grid window");
    app.alignBoxes();
    int original=app.panels[0].entries.at(0);
    int xx=(app.pos(0).w-app.cols(0)*76)/2+32;
    send(h0,WM_LBUTTONDBLCLK,xx,60);
    check(app.testLaunch==m.items[original].path&&!app.testSelect,"double click launch target stub");
    send(h0,WM_LBUTTONDOWN,xx,60);
    app.dropTarget=1;app.boardDrag=true;app.endGesture(true);
    check(m.items[original].group==L"agent"&&app.panels[0].entries.empty(),"cross grid assignment");
    app.move(original,-1);
    app.pos(2).h=124;app.placePanel(2);app.scrollPanel(2,1);
    check(app.panels[2].first==1,"scroll grid");
    app.alignBoxes();
    S mount=testRoot+L"\\演示Agent";
    check(touch(L"演示Agent\\mapped.txt"),"make mapping fixture");
    check(app.attachFolder(mount)&&settled(),"map fixture and load");
    check(app.mapped(5)&&app.panels[5].entries.size()==1&&app.watchCount==2,"mapped item and watches");
    check(!app.attachFolder(mount)&&!app.attachFolder(testRoot),"reject duplicate mapping");
    if(app.panels[5].entries.size()==1){
        int v=app.panels[5].entries.front();
        app.move(v,0);check(m.items[v].mapped&&m.filter(5).size()==1,"mapped protected");
    }
    app.pos(1).tone=2;app.toggleRoll(1);m.alpha=175;m.save();
    Model prefs;prefs.config=m.config;prefs.read();
    check(prefs.positions[L"agent"].rolled&&prefs.positions[L"agent"].tone==2&&prefs.alpha==175&&prefs.mounts.size()==1,"layout and mounts reload");
    m.removeGroup(5);app.syncBoards(true);app.resetWatches();
    check(GetFileAttributesW((mount+L"\\mapped.txt").c_str())!=INVALID_FILE_ATTRIBUTES&&m.mounts.empty(),"unmap keeps original");
    printf("%d checks, %d failures\n",tests,failed);fflush(stdout);
    return failed?5:0;
}
