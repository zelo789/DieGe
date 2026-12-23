#pragma once
#include <shlobj.h>
#include <shlwapi.h>
#include <algorithm>
#include <vector>
#include <map>
#include <string>
#include <string_view>
#include <cwchar>
#include "classify.h"
using S=std::wstring;
using std::vector;
using std::to_wstring;
constexpr int maxGroups=10;
static const wchar_t *appName=L"叠格桌面";
static S folder(int n) {
    wchar_t path[MAX_PATH]={};
    if(FAILED(SHGetFolderPathW(nullptr,n,nullptr,SHGFP_TYPE_CURRENT,path))) return {};
    return path;
}
static S trim(S s) {
    auto a=s.find_first_not_of(L" \t\r\n　");
    if(a==S::npos) return {};
    return s.substr(a,s.find_last_not_of(L" \t\r\n　")-a+1);
}
struct Group { S id,name; };
struct Layout { int x=0,y=0,w=0,h=0,rolled=0,tone=0; };
struct Entry {
    S path,name,original,group;
    bool directory=false;
    HICON icon=nullptr;
    bool mapped=false;
    FILETIME modified{};
};
struct Model {
    vector<Group> groups;
    vector<Entry> items;
    std::map<S,S> manual;
    std::map<S,S> mounts;
    std::map<S,Layout> positions;
    int alpha=225;
    bool boards=true;
    vector<S> roots;
    S config;
    int x=INT_MIN,y=INT_MIN;
    bool top=false, compact=false;
    int unreadable=0;

    Model():groups{{L"games",L"游戏"},{L"agent",L"AGENT"},{L"files",L"文件"},
                   {L"folders",L"文件夹"},{L"apps",L"应用"}}{}
    int index(const S& id) const {
        for(size_t i=0;i<groups.size();++i) if(id==groups[i].id) return int(i);
        return -1;
    }
    // Normalize local absolute paths without resolving shortcuts, symlinks or network paths.
    static S mountPath(S path) {
        if(path.size()<3 || path.size()>32760 || path.find_first_of(L"\r\n\t*?\"<>|")!=S::npos ||
           path.find(L'\0')!=S::npos)return {};
        std::replace(path.begin(),path.end(),L'/',L'\\');
        if(!((path[0]>=L'A'&&path[0]<=L'Z')||(path[0]>=L'a'&&path[0]<=L'z')) ||
           path[1]!=L':' || path[2]!=L'\\' || path.find(L':',2)!=S::npos)return {};
        DWORD n=GetFullPathNameW(path.c_str(),0,nullptr,nullptr);
        if(!n||n>32761)return {};
        S result(n,0);
        DWORD actual=GetFullPathNameW(path.c_str(),n,result.data(),nullptr);
        if(!actual||actual>=n)return {};
        result.resize(actual);
        while(result.size()>3&&result.back()==L'\\')result.pop_back();
        return result;
    }
    static bool sameRoot(const S& a,const S& b){
        return CompareStringOrdinal(a.c_str(),-1,b.c_str(),-1,TRUE)==CSTR_EQUAL;
    }
    bool canMount(const S& path) const {
        auto p=mountPath(path);
        if(p.empty())return false;
        for(auto& root:roots)if(sameRoot(p,mountPath(root)))return false;
        for(auto& mount:mounts)if(sameRoot(p,mountPath(mount.second)))return false;
        return true;
    }
    vector<std::pair<S,S>> sources() const {
        vector<std::pair<S,S>> result;
        auto add=[&](S path,const S& id) {
            if(path.empty())return;
            for(auto& s:result)if(sameRoot(path,s.first))return;
            result.emplace_back(std::move(path),id);
        };
        for(auto& root:roots) {
            auto path=mountPath(root);
            // A Windows desktop may itself be redirected to a UNC share.
            if(path.empty()&&PathIsUNCW(root.c_str()))path=root;
            add(std::move(path),{});
        }
        for(auto& mount:mounts)if(index(mount.first)>=5)add(mountPath(mount.second),mount.first);
        return result;
    }
    vector<S> watchPaths() const {
        vector<S> paths;
        for(auto& s:sources())paths.push_back(std::move(s.first));
        return paths;
    }
    void init() {
        for(int n:{CSIDL_DESKTOPDIRECTORY,CSIDL_COMMON_DESKTOPDIRECTORY}) {
            S r=folder(n);
            if(!r.empty() && (roots.empty() || lstrcmpiW(r.c_str(),roots[0].c_str()))) roots.push_back(r);
        }
        auto loc=folder(CSIDL_LOCAL_APPDATA);
        if(!loc.empty())config=loc+L"\\DieGe\\layout.txt";
        read();
    }
    void read(){
        HANDLE f=CreateFileW(config.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        if(f==INVALID_HANDLE_VALUE)return;
        DWORD n=GetFileSize(f,nullptr),got=0;
        if(n>4*1024*1024 || n%2 || n<2){CloseHandle(f);return;}
        S s(n/2,0);
        BOOL ok=ReadFile(f,&s[0],n,&got,nullptr);
        CloseHandle(f);
        if(!ok || got!=n || s[0]!=0xfeff)return;
        size_t end;
        for(size_t i=1;i<s.size();i=end+1) {
            end=s.find(L'\n',i); if(end==S::npos)break;
            S line=s.substr(i,end-i);
            auto t=line.find(L'\t',2);
            if(line.size()<4 || t==S::npos || line[1]!=L'\t')continue;
            S a=line.substr(2,t-2),b=line.substr(t+1);
            if(a.empty()||b.empty()||line.find(L'\0')!=S::npos)continue;
            if(line[0]=='G' && b.size()<=12) {
                int j=index(a);
                if(j>=0)groups[j].name=b;
                else if(groups.size()<maxGroups && a[0]=='c' && a.size()<=8)groups.push_back({a,b});
            } else if(line[0]=='D' && index(a)>=5 && !mounts.count(a) && canMount(b))mounts[a]=mountPath(b);
            else if(line[0]=='M' && index(a)>=0 && !mounts.count(a)) manual[b]=a;
            else if(line[0]=='B'){
                boards=a!=L"0";
                auto v=_wtoi(b.c_str());
                if(v>=1&&v<=255)alpha=v;
            }else if(line[0]=='L' && index(a)>=0){
                int v[6]{};
                const wchar_t* cur=b.c_str();
                bool valid=true;
                for(int k=0;k<6;++k){
                    wchar_t* next=nullptr;
                    long value=std::wcstol(cur,&next,10);
                    if(cur==next||*next!=(k==5?L'\0':L',')){valid=false;break;}
                    v[k]=int(value);cur=next+1;
                }
                if(valid && v[0]>=-200000 && v[0]<=200000 && v[1]>=-200000 && v[1]<=200000 &&
                   v[2]>0 && v[2]<=200000 && v[3]>0 && v[3]<=200000)
                    positions[a]={v[0],v[1],v[2],v[3],v[4]!=0,v[5]};
            }
            else if(line[0]=='P'){x=_wtoi(a.c_str());y=_wtoi(b.c_str());}
            else if(line[0]=='S'){top=a==L"1";compact=b==L"1";}
        }
    }
    bool save(){
        if(config.empty())return false;
        CreateDirectoryW(config.substr(0,config.rfind(L'\\')).c_str(),nullptr);
        S contents=L"\ufeffS\t"+to_wstring(top)+L"\t"+to_wstring(compact)+L"\n";
        contents+=L"B\t"+to_wstring(boards)+L"\t"+to_wstring(alpha)+L"\n";
        if(x!=INT_MIN)contents+=L"P\t"+to_wstring(x)+L"\t"+to_wstring(y)+L"\n";
        for(auto& g:groups)contents+=L"G\t"+g.id+L"\t"+g.name+L"\n";
        for(auto& s:sources())if(!s.second.empty())contents+=L"D\t"+s.second+L"\t"+s.first+L"\n";
        for(auto& p:positions)if(index(p.first)>=0){
            auto& v=p.second;
            contents+=L"L\t"+p.first+L"\t"+to_wstring(v.x)+L","+to_wstring(v.y)+L","+
                to_wstring(v.w)+L","+to_wstring(v.h)+L","+to_wstring(v.rolled)+L","+to_wstring(v.tone)+L"\n";
        }
        for(auto& p:manual)if(!mounts.count(p.second))contents+=L"M\t"+p.second+L"\t"+p.first+L"\n";
        if(contents.size()>2*1024*1024)return false;
        S tmp=config+L".new";
        HANDLE f=CreateFileW(tmp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)return false;
        DWORD n=DWORD(contents.size()*sizeof(wchar_t)),done=0;
        BOOL ok=WriteFile(f,contents.data(),n,&done,nullptr);
        CloseHandle(f);
        if(ok && done==n && MoveFileExW(tmp.c_str(),config.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return true;
        DeleteFileW(tmp.c_str());return false;
    }
    bool rename(int j,const S& label) {
        auto name=trim(label);
        if(j>=int(groups.size()) || name.empty() || name.size()>12 || name.find_first_of(L"\t\r\n")!=S::npos)return false;
        for(size_t i=0;i<groups.size();i++) if(j!=int(i) && !lstrcmpiW(name.c_str(),groups[i].name.c_str()))return false;
        if(j<0){
            if(groups.size()>=maxGroups)return false;
            int n=1;
            while(index(L"c"+to_wstring(n))>=0)n++;
            S id=L"c"+to_wstring(n);
            positions.erase(id);mounts.erase(id);
            groups.push_back({id,name});
        }else groups.at(j).name=name;
        return true;
    }
    void removeGroup(int j){
        if(j<5||j>=int(groups.size()))return;
        auto id=groups[j].id;
        positions.erase(id);mounts.erase(id);
        for(auto it=manual.begin();it!=manual.end();)
            if(it->second==id)it=manual.erase(it);else ++it;
        for(auto& e:items) {
            if(e.mapped&&e.original==id&&e.icon){DestroyIcon(e.icon);e.icon=nullptr;}
            if(!e.mapped&&e.group==id)e.group=e.original;
        }
        items.erase(std::remove_if(items.begin(),items.end(),[&](const Entry& e){
            return e.mapped&&e.original==id;
        }),items.end());
        groups.erase(groups.begin()+j);
    }
    void assign(Entry& e,int j){
        if(e.mapped || j>=int(groups.size()) || (j>=0&&mounts.count(groups[j].id)))return;
        if(j<0){manual.erase(e.path);e.group=e.original;}
        else {e.group=groups.at(j).id;manual[e.path]=e.group;}
    }
    void clearIcons(){
        for(auto& e:items)if(e.icon){DestroyIcon(e.icon);e.icon=nullptr;}
    }
    void scan(){
        // Views point into the previous snapshot, which lives through the whole scan.
        vector<Entry> previous;
        previous.swap(items);
        std::map<std::wstring_view,Entry*> cached;
        for(auto& e:previous)if(e.icon)cached.emplace(e.path,&e);
        items.reserve(previous.size());
        unreadable=0;
        for(const auto& source:sources()) {
            auto& r=source.first;
            S prefix=r.back()==L'\\'?r:r+L"\\";
            WIN32_FIND_DATAW fd{};
            HANDLE h=FindFirstFileExW((prefix+L"*").c_str(),FindExInfoBasic,&fd,FindExSearchNameMatch,nullptr,0);
            if(h==INVALID_HANDLE_VALUE){if(GetLastError()!=ERROR_FILE_NOT_FOUND)unreadable++;continue;}
            do {
                auto flags=fd.dwFileAttributes;
                if(flags&(FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_SYSTEM))continue;
                S file=fd.cFileName;
                if(file.empty() || file==L"." || file==L".." || file.rfind(L"~$",0)==0 || !lstrcmpiW(file.c_str(),L"desktop.ini"))continue;
                Entry e; e.path=prefix+file; e.name=file; e.directory=(flags&FILE_ATTRIBUTE_DIRECTORY)!=0;
                e.mapped=!source.second.empty();
                e.modified=fd.ftLastWriteTime;
                auto old=cached.find(e.path);
                if(old!=cached.end()&&old->second->directory==e.directory&&
                   CompareFileTime(&e.modified,&old->second->modified)==0){
                    e.icon=old->second->icon;
                    old->second->icon=nullptr;
                }
                S hint;
                if(!e.directory){
                    S ext=desk::rules::lower(PathFindExtensionW(file.c_str()));
                    if(ext==L".lnk"||ext==L".url"||ext==L".website")e.name=file.substr(0,file.size()-ext.size());
                    // Read only the URL field of a small, local Internet shortcut to recognize Steam/Epic.
                    if(!e.mapped && ext==L".url" && !fd.nFileSizeHigh && fd.nFileSizeLow<=16384 &&
                        !(flags&(FILE_ATTRIBUTE_OFFLINE|FILE_ATTRIBUTE_REPARSE_POINT|0x440000)) &&
                        !PathIsUNCW(e.path.c_str()) && !PathIsNetworkPathW(e.path.c_str())){
                        wchar_t value[256]={};
                        GetPrivateProfileStringW(L"InternetShortcut",L"URL",L"",value,256,e.path.c_str());
                        hint=value;
                    }
                }
                if(e.mapped)e.original=e.group=source.second;
                else {
                    e.original=desk::classify(file,e.directory,hint);
                    auto m=manual.find(e.path);
                    e.group=m==manual.end()||mounts.count(m->second)||index(m->second)<0?e.original:m->second;
                }
                items.push_back(std::move(e));
            }while(FindNextFileW(h,&fd));
            if(GetLastError()!=ERROR_NO_MORE_FILES)unreadable++;
            FindClose(h);
        }
        for(auto& e:previous)if(e.icon)DestroyIcon(e.icon);
        std::sort(items.begin(),items.end(),[](const Entry& a,const Entry& b){
            int c=StrCmpLogicalW(a.name.c_str(),b.name.c_str());
            return c==0?a.path<b.path:c<0;
        });
    }
    vector<int> filter(int group,const S& search=L"")const {
        vector<int> result;
        if(group>=int(groups.size()))return result;
        for(size_t i=0;i<items.size();i++){
            auto& e=items[i];
            if(group>=0 && e.group!=groups[group].id)continue;
            if(!search.empty() && !StrStrIW(e.name.c_str(),search.c_str()))continue;
            result.push_back(int(i));
        }
        return result;
    }
};
