#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define UNICODE
#define _UNICODE
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <windowsx.h>
#include <objidl.h>
#include <shellapi.h>
#include <commctrl.h>
#include <dwmapi.h>
#include <cstdio>
#include <memory>
#include "desktop.h"
#include "iconcache.h"
#include "icons.h"
#include "paint.h"
#include "surface.h"
#include "boardlayout.h"

using ui::Box;
using ui::Painter;
#ifndef DIEGE_TEST
constexpr wchar_t windowClass[]=L"DieGe.Desktop.1";
#endif
enum : UINT {trayMsg=WM_APP+1, loadedMsg, doneMsg, reopenMsg, refreshMsg, boardMsg};
enum : int {BBack=1,BSearch,BAdd,BMenu,BHide,BPrev,BNext,BConfirm,BCancel, BGroup=100,BItem=1000};
enum : int {MHome=1,MSearch,MNew,MRefresh,MTop,MCompact,MGuide,MHide,MExit,MResetPos,MShow,MAbout,
            MRename,MRemove,MAuto,MReveal,MOpen,MNewMove,MDesktop,MSet=200};
constexpr int width=548;
const int iconSize=42;
struct Job {
    HWND hwnd;
    UINT epoch;
    vector<std::pair<S,bool>> list;
    vector<int> indices;
};
static DWORD WINAPI loadWorker(void* arg) {
    std::unique_ptr<Job> job((Job*)arg);
    HRESULT com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    for(size_t j=0;j<job->list.size();j++) {
        auto& p=job->list[j];
        HICON icon=desk::loadIcon(p.first,p.second,48);
        if(icon&&!PostMessageW(job->hwnd,loadedMsg,(WPARAM(job->epoch)<<32)|UINT(job->indices[j]),LPARAM(icon)))DestroyIcon(icon);
    }
    if(SUCCEEDED(com))CoUninitialize();
    PostMessageW(job->hwnd,doneMsg,0,0);
    return 0;
}
struct App {
    Model model;
    IconCache thumbnails;
    bool resetCache=false;
    HWND window=nullptr, edit=nullptr,tip=nullptr;
    HFONT editFont=nullptr;
    HICON logo=nullptr;
    HBRUSH white=CreateSolidBrush(RGB(255,255,255));
    UINT taskbarMsg=0;
    NOTIFYICONDATAW tray{};
    bool installed=false,hotkey=false,loading=false,queued=false,busy=false,dirty=false;
    bool dragging=false,tracking=false,editing=false,searching=false,positioned=false,updating=false;
    int group=-1,page=0,pages=1,hover=0,pressed=0,kbd=0,editGroup=-1,editItem=-1;
    int anchorX=0,anchorY=0,dragX=0,dragY=0,perPage=15;
    POINT pressAt{};
    S query,toast,tipText;
    float scale=1;
    vector<int> visible;
    vector<std::pair<int,Box>> hits;
    HANDLE watches[maxGroups+2]{};
    UINT epoch=0;
    bool more=false,regionEditing=false;
    DWORD watchCount=0;
    int groupRows()const{return (int(model.groups.size())+4)/5;}
    bool home()const{return group<0&&!searching;}
    int gridY()const{return 64+groupRows()*39+8;}
    int height()const{return home()?67+groupRows()*124+9:gridY()+(perPage/5)*99+48;}
    int p(int v)const{return ui::px(v,scale);}
    int un(int v)const{return int(std::floor(v/scale));}
    Box editBox()const{return {54,11,382,36};}
    Box groupBox(int i)const{
        if(home())return {14+(i%5)*104,58+(i/5)*124,104,123};
        return {17+(i%5)*104,61+(i/5)*39,98,32};
    }
    Box itemBox(int i)const{return {14+(i%5)*104,gridY()+(i/5)*99,104,98};}
    void area(int code,Box b){hits.push_back({code,b});}
    int hit(int x,int y)const{for(auto& h:hits)if(h.second.contains(x,y))return h.first;return 0;}
    void invalidate(){InvalidateRect(window,nullptr,FALSE);}
    void info(const S& s){toast=s;SetTimer(window,2,2150,nullptr);invalidate();}
    void save(){if(!model.save())info(L"未能保存设置，请检查本地写入权限");}
    void layout(){
        hits.clear();
        if(editing){
            area(BCancel,{13,11,34,36});area(BConfirm,{445,11,84,36});
        }else{
            if(!home())area(BBack,{13,11,34,36});
            if(!searching){
                area(BSearch,{379,11,34,36});area(BAdd,{417,11,34,36});
            }
            area(BMenu,{455,11,34,36});area(BHide,{493,11,36,36});
        }
        visible.clear();
        for(size_t i=0;i<model.groups.size();i++)if(!editing)area(BGroup+int(i),groupBox(int(i)));
        if(!home()){
            visible=model.filter(searching?-1:group,trim(query));
            pages=std::max(1,int(visible.size()+perPage-1)/perPage);
            page=std::clamp(page,0,pages-1);
            if(!editing){
                for(int i=page*perPage;i<std::min(int(visible.size()),(page+1)*perPage);i++)
                    area(BItem+visible[i],itemBox(i%perPage));
                if(page>0)area(BPrev,{401,height()-40,34,31});
                if(page+1<pages)area(BNext,{496,height()-40,34,31});
            }
        }
        hover=0;kbd=0;hideTip();
        invalidate();
    }
    void topButton(Painter& a,int id,int x){
        using namespace ui;
        int y=29;
        bool active=hover==id||pressed==id;
        if(active)a.box({x-17,12,34,34},10,pressed==id?0xdde6fc:light);
        int c=active?accent:dim;
        switch(id){
        case BSearch:a.search(x,y,c);break;
        case BAdd:a.plus(x,y,c);break;
        case BMenu:for(int i=-1;i<2;i++)a.dot(x+i*6.2f,y,1.8f,c);break;
        case BHide:a.line(x-6.5f,y,x+6.5f,y,c,1.9f);break;
        case BBack:case BCancel:a.chevron(x-1,y,-1,c);break;
        }
    }
    void header(Painter& a){
        using namespace ui;
        if(editing||searching){
            topButton(a,editing?BCancel:BBack,30);
            auto b=editBox();
            a.box(b,10,0xffffff,255,0x6d8bf8);
            if(searching&&!editing)a.search(72,29,accent);
            if(editing){
                a.box({445,11,84,36},11,hover==BConfirm?0x2647c5:accent);
                a.text(editGroup<0?L"新建":L"保存",{445,11,84,36},14,0xffffff,true,DT_CENTER);
                return;
            }
        }else{
            int w;
            if(home()){
                a.icon(logo,21,16,26);
                w=a.text(appName,{56,10,196,38},17,ink,true)+56;
            }else{
                topButton(a,BBack,30);
                int tw=a.text(model.groups[group].name,{54,10,218,38},18,ink,true);
                w=54+std::min(tw,218);
            }
            int count=home()?int(model.items.size()):int(visible.size());
            S countText=to_wstring(count)+L" 项";
            a.text(countText,{w+12,12,76,36},13,dim);
            topButton(a,BSearch,396);topButton(a,BAdd,434);
        }
        topButton(a,BMenu,472);topButton(a,BHide,511);
    }
    void folders(Painter& a) {
        using namespace ui;
        for(size_t i=0;i<model.groups.size();i++) {
            auto b=groupBox(int(i));int x=b.mx(),y=b.y+6;
            auto indices=model.filter(int(i));
            bool focus=hover==BGroup+int(i)||kbd==BGroup+int(i);
            if(!home()){
                bool selected=!searching&&group==int(i);
                int col=selected||focus?tone[i]:dim;
                a.box(b,11,(selected||focus)?pale[i]:0xedeff7,255,dragging&&focus?tone[i]:-1);
                if(selected)a.dot(b.x+12,b.my(),3,col);
                a.text(model.groups[i].name,{b.x+(selected?18:5),b.y,b.w-(selected?26:10),b.h},13,col,selected||focus,DT_CENTER);
                continue;
            }
            if(focus)y-=3;
            if(pressed==BGroup+int(i))y+=2;
            Box tile{x-41,y,82,82};
            if(focus)a.box(tile.inset(-4),26,tone[i],24,tone[i]);
            a.box({tile.x,y+2,82,82},22,tone[i],25);
            a.box(tile,22,pale[i],255,0xffffff);
            for(size_t j=0;j<4;j++) {
                int ix=x-31+34*(j%2),iy=y+10+34*(j/2);
                if(j<indices.size())a.icon(model.items[indices[j]].icon,ix,iy,28);
                else a.box({ix+2,iy+2,24,24},7,0xffffff,118);
            }
            if(indices.empty()){
                a.box({x-17,y+24,34,34},15,0xffffff,246);
                a.plus(x,y+41,tone[i]);
            }
            auto name=model.groups[i].name;
            S n=to_wstring(indices.size());
            int cw=8*int(n.size())+5;
            auto old=SelectObject(a.dc,a.getFont(14,true));SIZE m{};
            GetTextExtentPoint32W(a.dc,name.data(),int(name.size()),&m);SelectObject(a.dc,old);
            int nw=std::min(91-cw,un(m.cx)+2);
            int start=x-(nw+cw+4)/2;
            a.text(name,{start,b.y+94,nw,24},14,focus?tone[i]:ink,true,DT_CENTER);
            a.text(n,{start+nw+3,b.y+95,cw,23},12,dim,false,DT_CENTER);
        }
    }
    void contents(Painter& a) {
        using namespace ui;
        if(visible.empty()){
            int x=width/2,cy=gridY()+(perPage/5)*99/2-38;
            a.box({x-30,cy-30,60,60},22,light);
            if(searching)a.search(x,cy,accent);else a.plus(x,cy,accent);
            a.text(searching?L"没有找到匹配项":L"这个分组还是空的",{0,cy+42,width,28},16,ink,true,DT_CENTER);
            a.text(searching?L"试试其他文件名或应用名":L"切换到其他分组，把图标拖到这个组名上",{0,cy+74,width,24},13,dim,false,DT_CENTER);
        }
        for(int i=page*perPage;i<std::min(int(visible.size()),(page+1)*perPage);i++) {
            int j=visible[i];auto& e=model.items[j];auto b=itemBox(i%perPage);
            bool active=hover==BItem+j||kbd==BItem+j;
            if(active||pressed==BItem+j)a.box(b.inset(2),14,pressed==BItem+j?0xdbe5ff:light);
            a.icon(e.icon,b.mx()-iconSize/2,b.y+7,iconSize);
            a.fileTitle(e.name,{b.x+5,b.y+54,b.w-10,18},active?accent:ink);
        }
        const int y=height()-47;
        a.line(23,y,width-23,y,divider,1);
        if(toast.empty()){
            S msg=dragging?L"松开鼠标，放入上方分组":searching?L"找到 "+to_wstring(visible.size())+L" 项，点击打开":L"单击打开  ·  拖到上方组名可调整分组";
            a.text(msg,{24,y+5,370,36},12,dim);
        }
        if(pages>1) {
            if(hover==BPrev)a.box({401,y+7,34,31},9,light);
            if(hover==BNext)a.box({496,y+7,34,31},9,light);
            a.chevron(418,y+23,-1,page?dim:0xc4cbe0);
            a.text(to_wstring(page+1)+L" / "+to_wstring(pages),{435,y+6,60,33},13,dim,false,DT_CENTER);
            a.chevron(513,y+23,1,page+1<pages?dim:0xc4cbe0);
        }
        if(dragging&&pressed>=BItem){
            a.box({dragX-25,dragY-25,50,50},15,0xffffff,242,accent);
            a.icon(model.items[pressed-BItem].icon,dragX-18,dragY-18,36);
        }
    }
    void paint(HDC dc) {
        using namespace ui;
        Painter a(dc,scale);
        RECT rc{};GetClientRect(window,&rc);
        auto b=CreateSolidBrush(rgb(bg));FillRect(dc,&rc,b);DeleteObject(b);
        header(a);folders(a);if(!home())contents(a);
        if(!toast.empty()){
            if(home()){
                a.box({12,height()-43,width-24,36},12,ink,247);
                a.text(toast,{20,height()-43,width-40,36},13,0xffffff,false,DT_CENTER);
            }else a.text(toast,{24,height()-42,367,36},13,accent);
        }
    }

#include "boards.h"
#include "boardmenu.h"
#include "actions.h"
#include "events.h"
};
static App app;
static LRESULT CALLBACK proc(HWND hwnd,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_NCCREATE)app.window=hwnd;
    return app.handle(hwnd,msg,w,l);
}
#include "start.h"
