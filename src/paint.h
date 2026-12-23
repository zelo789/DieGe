#pragma once
#include <gdiplus.h>
#include <cmath>
namespace ui {
using namespace Gdiplus;
struct Box {
    int x,y,w,h;
    bool contains(int a,int b)const{return a>=x&&b>=y&&a<x+w&&b<y+h;}
    Box inset(int v)const{return {x+v,y+v,w-v*2,h-v*2};}
    int mx()const{return x+w/2;}
    int my()const{return y+h/2;}
};
constexpr int bg=0xf7f9fe, ink=0x192344, dim=0x65718d, subtle=0x8390ad,
              accent=0x365ade, light=0xe8eefc,divider=0xe1e6f2;
const int tone[]={0x7251c5,0x0b816e,0x3565c1,0xa35c19,0xb44a69,0x167c9f,0x735fc9,0x418344,0xb05040,0x576797};
const int pale[]={0xe7e2ff,0xd6f3eb,0xddeafe,0xffebd4,0xf9dfe9,0xd4effa,0xe9e5ff,0xdff2d9,0xffe2de,0xe1e8f5};
inline COLORREF rgb(int c){return RGB((c>>16)&255,(c>>8)&255,c&255);}
inline Color color(int c,int a=255){return Color(a,(c>>16)&255,(c>>8)&255,c&255);}
inline int px(double i,float scale){return int(std::lround(i*scale));}
inline HFONT font(int z,float scale,bool bold=false) {
    return CreateFontW(-px(z,scale),0,0,0,bold?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Microsoft YaHei UI");
}
struct Painter {
    HDC dc;
    float s;
    Graphics g;
    HFONT fonts[2][24]{};
    Painter(HDC d,float scale):dc(d),s(scale),g(d) {
        SetBkMode(dc,TRANSPARENT);g.ScaleTransform(s,s);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
    }
    ~Painter(){for(auto& list:fonts)for(auto f:list)if(f)DeleteObject(f);}
    int p(double v){return px(v,s);}
    RECT rect(Box b){return {p(b.x),p(b.y),p(b.x+b.w),p(b.y+b.h)};}
    void box(Box b,int radius,int c,int opacity=255,int edge=-1){
        GraphicsPath path;
        if(radius<1)path.AddRectangle(Rect(b.x,b.y,b.w,b.h));
        else{
            int d=std::min(2*radius,std::min(b.h,b.w));
            path.AddArc(b.x,b.y,d,d,180,90);
            path.AddArc(b.x+b.w-d,b.y,d,d,270,90);
            path.AddArc(b.x+b.w-d,b.y+b.h-d,d,d,0,90);
            path.AddArc(b.x,b.y+b.h-d,d,d,90,90);
            path.CloseFigure();
        }
        SolidBrush br(color(c,opacity));g.FillPath(&br,&path);
        if(edge>=0){Pen pen(color(edge,85),1.0f);g.DrawPath(&pen,&path);}
    }
    void dot(float x,float y,float r,int c,bool stroke=false,float weight=1.7f){
        if(stroke){Pen pen(color(c),weight);g.DrawEllipse(&pen,x-r,y-r,2*r,2*r);}
        else{SolidBrush br(color(c));g.FillEllipse(&br,x-r,y-r,2*r,2*r);}
    }
    void line(float x,float y,float a,float b,int c,float weight=1.6f){
        Pen pn(color(c),weight);pn.SetLineCap(LineCapRound,LineCapRound,DashCapRound);
        g.DrawLine(&pn,x,y,a,b);
    }
    void chevron(int x,int y,int side,int c,int size=5){
        line(x-side*size/2.f,y-size,x+side*size/2.f,y,c,1.9f);
        line(x-side*size/2.f,y+size,x+side*size/2.f,y,c,1.9f);
    }
    void plus(int x,int y,int c){line(x-7,y,x+7,y,c,1.9f);line(x,y-7,x,y+7,c,1.9f);}
    void search(int x,int y,int c){dot(x-1.5f,y-1.5f,6,c,true,1.8f);line(x+3,y+3,x+7.5f,y+7.5f,c,1.9f);}
    void icon(HICON ic,int x,int y,int size) {
        if(!ic){box({x+2,y+2,size-4,size-4},size/4,0xffffff,165);return;}
        g.Flush(FlushIntentionSync);
        DrawIconEx(dc,p(x),p(y),ic,p(size),p(size),0,nullptr,DI_NORMAL);
    }
    HFONT getFont(int z,bool bold){
        auto& f=fonts[bold?1:0][z]; if(!f)f=font(z,s,bold);return f;
    }
    int text(const S& t,Box b,int z,int c,bool bold=false,UINT align=DT_LEFT) {
        if(t.empty())return 0;
        g.Flush(FlushIntentionSync);
        auto old=SelectObject(dc,getFont(z,bold));
        SetTextColor(dc,rgb(c));
        RECT r=rect(b);
        DrawTextW(dc,t.c_str(),int(t.size()),&r,DT_NOPREFIX|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|align);
        SIZE sz{};GetTextExtentPoint32W(dc,t.c_str(),int(t.size()),&sz);
        SelectObject(dc,old);
        return int(std::ceil(sz.cx/s));
    }
    void fileTitle(S name,Box b,int c,int size=13) {
        auto old=SelectObject(dc,getFont(size,false));
        int fit=0;SIZE sz{};
        GetTextExtentExPointW(dc,name.data(),int(name.size()),p(b.w-1),&fit,nullptr,&sz);
        if(fit>0&&fit<int(name.size())){
            auto latin=[](wchar_t ch){return (ch>=L'a'&&ch<=L'z')||(ch>=L'A'&&ch<=L'Z')||(ch>=L'0'&&ch<=L'9');};
            int cut=fit;
            while(cut>0&&latin(name[cut-1])&&latin(name[cut]))--cut;
            if(cut>=3&&cut<fit){
                SIZE rest{};
                GetTextExtentPoint32W(dc,name.data()+cut,int(name.size())-cut,&rest);
                if(rest.cx<=p(b.w-1))fit=cut;
            }
        }
        SelectObject(dc,old);
        if(fit<=0||fit>=int(name.size())){text(name,b,size,c,false,DT_CENTER);return;}
        if(IS_HIGH_SURROGATE(name[fit-1]))--fit;
        text(trim(name.substr(0,fit)),b,size,c,false,DT_CENTER);
        b.y+=size+4;text(trim(name.substr(fit)),b,size,c,false,DT_CENTER);
    }
};
} // namespace ui
