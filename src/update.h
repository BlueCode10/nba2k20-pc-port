// Updates from the project's GitHub releases: the launcher asks GitHub for the latest release once at start.
// If it is newer, one click downloads the release zip, checks its SHA-256 against the one GitHub lists,
// takes nba2k20.exe out of it and swaps it in beside the old one. Only nba2k20.exe is replaced: game files, saves, settings and ANGLE stay as they are.
// The game itself never goes online; only the launcher talks to api.github.com and github.com.
#pragma once
#include "files.h"
#include <bcrypt.h>
#include <thread>
#include <atomic>
namespace update{
inline const char*VERSION="0.1.6";            // keep in step with nba.rc and the release tag
inline const char*API="https://api.github.com/repos/BlueCode10/nba2k20-pc-port/releases/latest";
inline bool personal=false;                   // set to switch the update check off (UPDATE_URL still works, for tests)
namespace w{ using H=void*; struct URLC{ DWORD size; LPWSTR scheme; DWORD schemeLen; int nScheme; LPWSTR host; DWORD hostLen; WORD port; LPWSTR user; DWORD userLen; LPWSTR pass; DWORD passLen; LPWSTR path; DWORD pathLen; LPWSTR extra; DWORD extraLen; };
  enum{ AUTO_PROXY=4, DEFAULT_PROXY=0, SECURE=0x00800000, HTTPS=2, STATUS=19, NUMBER=0x20000000 };
  inline HMODULE dll(){ static HMODULE m=LoadLibraryExA("winhttp.dll",0,LOAD_LIBRARY_SEARCH_SYSTEM32); return m; }
  template<class F> F fn(const char*n){ return dll()?(F)(void*)GetProcAddress(dll(),n):nullptr; }
#define WF(r,n,...) inline r n(__VA_ARGS__)
  inline H Open(LPCWSTR a,DWORD t){ static auto f=fn<H(WINAPI*)(LPCWSTR,DWORD,LPCWSTR,LPCWSTR,DWORD)>("WinHttpOpen"); return f?f(a,t,0,0,0):0; }
  inline H Connect(H s,LPCWSTR h,WORD p){ static auto f=fn<H(WINAPI*)(H,LPCWSTR,WORD,DWORD)>("WinHttpConnect"); return f?f(s,h,p,0):0; }
  inline H Request(H c,LPCWSTR path,DWORD fl){ static auto f=fn<H(WINAPI*)(H,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR*,DWORD)>("WinHttpOpenRequest"); return f?f(c,L"GET",path,0,0,0,fl):0; }
  inline void Timeouts(H r,int a,int b,int c,int d){ static auto f=fn<BOOL(WINAPI*)(H,int,int,int,int)>("WinHttpSetTimeouts"); if(f) f(r,a,b,c,d); }
  inline bool Send(H r,LPCWSTR h){ static auto f=fn<BOOL(WINAPI*)(H,LPCWSTR,DWORD,LPVOID,DWORD,DWORD,DWORD_PTR)>("WinHttpSendRequest"); return f&&f(r,h,(DWORD)-1,0,0,0,0); }
  inline bool Receive(H r){ static auto f=fn<BOOL(WINAPI*)(H,LPVOID)>("WinHttpReceiveResponse"); return f&&f(r,0); }
  inline DWORD Status(H r){ static auto f=fn<BOOL(WINAPI*)(H,DWORD,LPCWSTR,LPVOID,LPDWORD,LPDWORD)>("WinHttpQueryHeaders"); DWORD c=0,n=sizeof c; if(f) f(r,STATUS|NUMBER,0,&c,&n,0); return c; }
  inline bool Read(H r,void*b,DWORD n,DWORD*got){ static auto f=fn<BOOL(WINAPI*)(H,LPVOID,DWORD,LPDWORD)>("WinHttpReadData"); return f&&f(r,b,n,got); }
  inline void Close(H h){ static auto f=fn<BOOL(WINAPI*)(H)>("WinHttpCloseHandle"); if(f&&h) f(h); }
  inline bool Crack(LPCWSTR u,URLC*c){ static auto f=fn<BOOL(WINAPI*)(LPCWSTR,DWORD,DWORD,URLC*)>("WinHttpCrackUrl"); return f&&f(u,0,0,c); }
#undef WF
  inline HMODULE bc(){ static HMODULE m=LoadLibraryExA("bcrypt.dll",0,LOAD_LIBRARY_SEARCH_SYSTEM32); return m; }
  template<class F> F bf(const char*n){ return bc()?(F)(void*)GetProcAddress(bc(),n):nullptr; } }
enum St{ IDLE,CHECKING,CURRENT,NEWER,DOWNLOADING,READY,FAILED,OFF,MANUAL }; // MANUAL: newer, but the release has no zip to update from
inline std::atomic<int> st{IDLE}, pct{0}; inline u64 dlSize=0; inline std::string latest,url,sha,err,page="https://github.com/BlueCode10/nba2k20-pc-port/releases/latest"; inline std::mutex mx; inline HWND notify=0; inline bool restart=false;
inline const char*mine(){ const char*e=getenv("UPDATE_FAKE_VERSION"); return e?e:VERSION; }
inline std::array<int,3> ver(std::string s){ std::array<int,3> v{0,0,0}; size_t i=s.find_first_of("0123456789"); if(i==std::string::npos) return v; sscanf(s.c_str()+i,"%d.%d.%d",&v[0],&v[1],&v[2]); return v; }
inline void poke(){ if(notify) InvalidateRect(notify,0,0); }
// one GET, following redirects; body into out (or a file when f is set). false + err on any failure
inline bool get(const std::string&u,std::string*out,HANDLE f,u64 expect=0){
  std::wstring wu(u.begin(),u.end()); w::URLC c{sizeof c}; wchar_t host[256],path[2048]; c.host=host; c.hostLen=256; c.path=path; c.pathLen=2048; c.schemeLen=1; c.extraLen=1;
  if(!w::dll()){ err="Windows web access is missing"; return false; } if(!w::Crack(wu.c_str(),&c)){ err="bad address"; return false; } std::wstring full(path,c.pathLen); if(c.extra&&c.extraLen) full+=std::wstring(c.extra,c.extraLen); host[std::min<DWORD>(c.hostLen,255)]=0;
  w::H s=w::Open(L"nba2k20-pc-port-launcher",w::AUTO_PROXY); if(!s) s=w::Open(L"nba2k20-pc-port-launcher",w::DEFAULT_PROXY); if(!s){ err="no internet access"; return false; }
  bool ok=false; w::H k=w::Connect(s,host,c.port); w::H r=k?w::Request(k,full.c_str(),c.nScheme==w::HTTPS?w::SECURE:0):0;
  if(r){ w::Timeouts(r,10000,10000,15000,30000); const wchar_t*h=L"Accept: application/vnd.github+json\r\n";
    if(w::Send(r,h)&&w::Receive(r)){ DWORD code=w::Status(r);
      if(code==200){ u64 got=0; std::vector<char> b(65536); DWORD a=0; ok=true; while(w::Read(r,b.data(),(DWORD)b.size(),&a)&&a){ if(out) out->append(b.data(),a); if(f){ DWORD wr; if(!WriteFile(f,b.data(),a,&wr,0)||wr!=a){ ok=false; err="could not write the download"; break; } } got+=a; if(expect) pct=(int)std::min<u64>(99,got*100/expect); a=0; } }
      else err=code==403||code==429?"GitHub is busy, try again later":code==404?"no release found":"GitHub answered "+std::to_string(code); }
    else err="could not reach GitHub"; }
  else if(err.empty()) err="could not reach GitHub";
  w::Close(r); w::Close(k); w::Close(s); return ok; }
// the text value of "key" in a JSON string, starting at from; "" if missing
inline std::string field(const std::string&j,const std::string&key,size_t from=0,size_t*at=0){ size_t i=j.find("\""+key+"\"",from); if(i==std::string::npos) return ""; i=j.find(':',i); if(i==std::string::npos) return ""; i=j.find_first_not_of(" \t\r\n",i+1); if(i==std::string::npos||j[i]!='"') return ""; size_t e=j.find('"',i+1); if(at) *at=e; return j.substr(i+1,e-i-1); }
inline void check(){ if(personal&&!getenv("UPDATE_URL")){ st=OFF; return; } st=CHECKING; poke(); std::thread([]{ std::string j; const char*api=getenv("UPDATE_URL"); if(!get(api?api:API,&j,0)){ std::lock_guard<std::mutex> g(mx); st=FAILED; poke(); return; }
    std::string tag=field(j,"tag_name"),u,h; u64 sz=0; size_t a=j.find("\"assets\""); for(size_t i=a; a!=std::string::npos&&(i=j.find("\"name\"",i))!=std::string::npos; i++){ size_t e; std::string n=lower(field(j,"name",i,&e)); if(n.rfind("nba2k20-pc-port",0)!=0||n.size()<4||n.compare(n.size()-4,4,".zip")) continue; /* the release zip */ size_t next=j.find("\"name\"",e); std::string d=field(j,"digest",e); size_t dpos=j.find("\"digest\"",e); if(dpos!=std::string::npos&&(next==std::string::npos||dpos<next)&&d.rfind("sha256:",0)==0) h=d.substr(7); size_t sp=j.find("\"size\"",e); if(sp!=std::string::npos&&(next==std::string::npos||sp<next)) sz=strtoull(j.c_str()+j.find(':',sp)+1,0,10); u=field(j,"browser_download_url",e); break; }
    std::string hp=field(j,"html_url"); std::lock_guard<std::mutex> g(mx); latest=tag; url=u; sha=h; dlSize=sz; if(hp.rfind("https://github.com/",0)==0) page=hp; bool nw=tag.size()&&ver(tag)>ver(mine()); st=nw?(u.size()?NEWER:MANUAL):CURRENT; poke(); }).detach(); }
inline std::string hex(const u8*p,int n){ static const char*d="0123456789abcdef"; std::string s; for(int i=0;i<n;i++){ s+=d[p[i]>>4]; s+=d[p[i]&15]; } return s; }
inline std::string sha256(const std::string&path){ FILE*f=fopen(path.c_str(),"rb"); if(!f) return ""; static auto op=w::bf<decltype(&BCryptOpenAlgorithmProvider)>("BCryptOpenAlgorithmProvider"); static auto cr=w::bf<decltype(&BCryptCreateHash)>("BCryptCreateHash"); static auto hd=w::bf<decltype(&BCryptHashData)>("BCryptHashData"); static auto fi=w::bf<decltype(&BCryptFinishHash)>("BCryptFinishHash"); static auto de=w::bf<decltype(&BCryptDestroyHash)>("BCryptDestroyHash"); static auto cl=w::bf<decltype(&BCryptCloseAlgorithmProvider)>("BCryptCloseAlgorithmProvider"); BCRYPT_ALG_HANDLE a; BCRYPT_HASH_HANDLE h; u8 out[32]; std::string r; if(op&&cr&&hd&&fi&&de&&cl&&!op(&a,BCRYPT_SHA256_ALGORITHM,0,0)){ if(!cr(a,&h,0,0,0,0,0)){ std::vector<u8> b(1<<20); size_t n; while((n=fread(b.data(),1,b.size(),f))>0) hd(h,b.data(),(ULONG)n,0); if(!fi(h,out,32,0)) r=hex(out,32); de(h); } cl(a,0); } fclose(f); return r; }
// download the zip beside the exe, check it, take nba2k20.exe out, then swap: running exes can be renamed on Windows, so the old one becomes nba2k20.old.exe
inline void start(){ if(st!=NEWER&&st!=FAILED) return; if(url.empty()){ check(); return; } st=DOWNLOADING; pct=0; err.clear(); poke(); std::thread([]{ std::string d=exeDir(),nw=d+"/nba2k20.new.exe",cur=d+"/nba2k20.exe",old=d+"/nba2k20.old.exe";
    auto fail=[&](const std::string&e){ DeleteFileA(nw.c_str()); std::lock_guard<std::mutex> g(mx); err=e; st=FAILED; poke(); };
    std::string zp=d+"/nba2k20.update.zip"; HANDLE f=CreateFileA(zp.c_str(),GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0); if(f==INVALID_HANDLE_VALUE) return fail("could not write in the game folder");
    bool ok=get(url,0,f,dlSize?dlSize:(8ull<<20)); CloseHandle(f); if(!ok){ DeleteFileA(zp.c_str()); return fail(err); }
    if(sha.size()&&sha256(zp)!=sha){ DeleteFileA(zp.c_str()); return fail("the download did not match GitHub's checksum"); }
    { Zip z; std::vector<u8> exe; std::string in; if(z.open(zp)) for(auto&e:z.m){ std::string n=lower(e.first); if(n=="nba2k20.exe"||(n.size()>12&&n.compare(n.size()-12,12,"/nba2k20.exe")==0)){ in=e.first; break; } }
      bool got=in.size()&&z.read(in,exe); DeleteFileA(zp.c_str()); if(!got) return fail("the download has no nba2k20.exe in it");
      if(exe.size()<2||exe[0]!='M'||exe[1]!='Z') return fail("the download is not a program");
      FILE*o=fopen(nw.c_str(),"wb"); bool wr=o&&fwrite(exe.data(),1,exe.size(),o)==exe.size(); if(o) fclose(o); if(!wr) return fail("could not write in the game folder"); }
    DeleteFileA(old.c_str()); if(!MoveFileExA(cur.c_str(),old.c_str(),MOVEFILE_REPLACE_EXISTING)) return fail("could not move the old nba2k20.exe aside");
    if(!MoveFileExA(nw.c_str(),cur.c_str(),MOVEFILE_REPLACE_EXISTING)){ MoveFileExA(old.c_str(),cur.c_str(),MOVEFILE_REPLACE_EXISTING); return fail("could not put the new nba2k20.exe in place"); }
    pct=100; st=READY; poke(); }).detach(); }
// the launcher calls this after its window closes, when the update is in place
inline void relaunch(){ if(!restart||getenv("UPDATE_NO_RESTART")) return; std::string d=exeDir(),c="\""+d+"/nba2k20.exe\""; STARTUPINFOA s{sizeof s}; PROCESS_INFORMATION p; if(CreateProcessA((d+"/nba2k20.exe").c_str(),c.data(),0,0,FALSE,0,0,d.c_str(),&s,&p)){ CloseHandle(p.hThread); CloseHandle(p.hProcess); } }
// the old exe from the last update; it may still be closing for a moment
inline void tidy(){ std::thread([]{ std::string o=exeDir()+"/nba2k20.old.exe"; for(int i=0;i<50&&exists(o);i++){ if(DeleteFileA(o.c_str())) break; Sleep(200); } DeleteFileA((exeDir()+"/nba2k20.new.exe").c_str()); DeleteFileA((exeDir()+"/nba2k20.update.zip").c_str()); }).detach(); }
inline std::string line(){ std::lock_guard<std::mutex> g(mx); switch(st.load()){ case CHECKING:return "checking for updates..."; case CURRENT:return "up to date"; case NEWER:return latest+" is available"; case DOWNLOADING:return "downloading "+latest+"... "+std::to_string(pct.load())+"%"; case READY:return latest+" is ready"; case FAILED:return (url.size()?"update failed: ":"update check failed: ")+err; case OFF:return "updates are off in this personal build"; case MANUAL:return latest+" is out on the GitHub page"; default:return ""; } }
}
