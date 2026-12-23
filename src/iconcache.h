#pragma once
#include <cstdint>
#include <array>

// A bounded cache of 48px BGRA thumbnails, not executable Shell data.
// No item paths, file contents, launch targets or URLs are serialized.
struct IconCache {
    static constexpr int N=48, cap=160;
    struct Frame {uint32_t p[N*N];};
    struct Header {uint32_t magic,count;uint64_t when;};
    std::map<uint64_t,Frame> frames;
    S path;
    uint64_t created=0;
    bool touched=false;
    static uint64_t now(){
        FILETIME t{};GetSystemTimeAsFileTime(&t);return (uint64_t(t.dwHighDateTime)<<32)|t.dwLowDateTime;
    }
    static uint64_t key(const Entry& e){
        // Type icons are shared. Shell-specific local file icons are keyed by path & mtime.
        S ext=desk::rules::lower(PathFindExtensionW(e.path.c_str()));
        bool per=!e.directory&&(ext==L".lnk"||ext==L".exe"||ext==L".ico");
        S value=e.directory?L"D":per?e.path:L"F"+ext;
        uint64_t h=14695981039346656037ULL;
        for(wchar_t x:value)h=(h^uint16_t(x))*1099511628211ULL;
        if(per){
            h=(h^e.modified.dwLowDateTime)*1099511628211ULL;
            h=(h^e.modified.dwHighDateTime)*1099511628211ULL;
        }
        return h;
    }
    void start(const S& config){
        if(config.empty())return;
        path=config.substr(0,config.rfind(L'\\'))+L"\\icons-v2.bin";
        created=now();
        auto file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        if(file==INVALID_HANDLE_VALUE)return;
        auto read=[&](void* dst,DWORD n){DWORD done=0;return ReadFile(file,dst,n,&done,nullptr)&&done==n;};
        Header h{};
        if(read(&h,sizeof(h))&&h.magic==0x32474344&&h.count<=cap&&h.when<=created&&
           created-h.when<3ULL*86400*10000000&&GetFileSize(file,nullptr)==sizeof(h)+h.count*(8+sizeof(Frame))){
            created=h.when;
            for(unsigned i=0;i<h.count;++i){
                uint64_t k;Frame f{};
                if(!read(&k,sizeof(k))||!read(&f,sizeof(f))){frames.clear();break;}
                frames.emplace(k,f);
            }
        }
        CloseHandle(file);
    }
    static HBITMAP bitmap(void** data){
        BITMAPINFO bi{};auto& h=bi.bmiHeader;h.biSize=sizeof(h);h.biWidth=N;h.biHeight=-N;
        h.biPlanes=1;h.biBitCount=32;h.biCompression=BI_RGB;
        return CreateDIBSection(nullptr,&bi,DIB_RGB_COLORS,data,nullptr,0);
    }
    void add(const Entry& e){
        if(!e.icon||frames.size()>=cap||path.empty())return;
        uint64_t k=key(e);if(frames.count(k))return;
        ICONINFO icon{};
        if(GetIconInfo(e.icon,&icon)){
            BITMAP meta{};
            if(icon.hbmColor&&GetObjectW(icon.hbmColor,sizeof(meta),&meta)&&
               meta.bmWidth==N&&meta.bmHeight==N&&meta.bmBitsPixel==32){
                Frame f{};
                BITMAPINFO bi{};auto& h=bi.bmiHeader;h.biSize=sizeof(h);h.biWidth=N;h.biHeight=-N;
                h.biPlanes=1;h.biBitCount=32;h.biCompression=BI_RGB;
                auto dc=CreateCompatibleDC(nullptr);
                if(dc&&GetDIBits(dc,icon.hbmColor,0,N,&f,&bi,DIB_RGB_COLORS)==N){
                    for(auto pixel:f.p)if(pixel>>24){frames.emplace(k,f);touched=true;break;}
                }
                if(dc)DeleteDC(dc);
            }
            if(icon.hbmColor)DeleteObject(icon.hbmColor);
            if(icon.hbmMask)DeleteObject(icon.hbmMask);
            if(frames.count(k))return;
        }
        void* bits=nullptr;
        HBITMAP color=bitmap(&bits);
        if(!color||!bits)return;
        HDC dc=CreateCompatibleDC(nullptr);
        if(dc){
            auto old=SelectObject(dc,color);ZeroMemory(bits,sizeof(Frame));
            if(DrawIconEx(dc,0,0,e.icon,N,N,0,nullptr,DI_NORMAL)){
                GdiFlush();
                Frame f{};CopyMemory(&f,bits,sizeof(f));
                bool alpha=false;
                for(auto pixel:f.p)if(pixel>>24){alpha=true;break;}
                if(alpha){frames.emplace(k,f);touched=true;}
            }
            SelectObject(dc,old);DeleteDC(dc);
        }
        DeleteObject(color);
    }
    HICON get(const Entry& e)const{
        auto it=frames.find(key(e));if(it==frames.end())return nullptr;
        void* bits=nullptr;auto bm=bitmap(&bits);if(!bm)return nullptr;
        CopyMemory(bits,&it->second,sizeof(Frame));
        unsigned char maskData[N*N/8]={};
        auto mask=CreateBitmap(N,N,1,1,maskData);
        ICONINFO info{TRUE,0,0,mask,bm};
        HICON out=mask?CreateIconIndirect(&info):nullptr;
        if(mask)DeleteObject(mask);DeleteObject(bm);return out;
    }
    void reset(){frames.clear();created=now();touched=true;}
    void flush(){
        if(!touched||path.empty())return;
        CreateDirectoryW(path.substr(0,path.rfind(L'\\')).c_str(),nullptr);
        S tmp=path+L".new";
        auto file=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE)return;
        auto write=[&](const void* src,DWORD n){DWORD done=0;return WriteFile(file,src,n,&done,nullptr)&&done==n;};
        Header h{0x32474344,uint32_t(frames.size()),created};
        bool ok=write(&h,sizeof(h));
        for(auto& it:frames)if(!(ok=ok&&write(&it.first,8)&&write(&it.second,sizeof(Frame))))break;
        CloseHandle(file);
        if(ok&&MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING))touched=false;
        else DeleteFileW(tmp.c_str());
    }
};
