// What one picture costs: graphics chip time, processor time and waiting, printed every 20 s. Shows what holds a slow PC back.
#pragma once
#include "libc.h"
#include <intrin.h>
// the small toolchain has no tlhelp32.h
struct ThreadEntry{ DWORD dwSize,cntUsage,th32ThreadID,th32OwnerProcessID; LONG basePri,deltaPri; DWORD flags; };
extern "C" __declspec(dllimport) HANDLE WINAPI CreateToolhelp32Snapshot(DWORD,DWORD); extern "C" __declspec(dllimport) BOOL WINAPI Thread32First(HANDLE,ThreadEntry*); extern "C" __declspec(dllimport) BOOL WINAPI Thread32Next(HANDLE,ThreadEntry*);
// How busy the graphics chip is with this game, in percent, from Windows' own counters (the ones Task Manager shows). Loaded at run time; -1 where Windows has none.
struct GpuUse{ using H=void*; struct Val{ DWORD status; double v; }; struct Item{ wchar_t*name; Val val; }; H q=0,c=0; LONG(WINAPI*collect)(H)=0; LONG(WINAPI*arr)(H,DWORD,DWORD*,DWORD*,Item*)=0;
  bool open(){ HMODULE m=LoadLibraryExA("pdh.dll",0,LOAD_LIBRARY_SEARCH_SYSTEM32); if(!m) return false; auto oq=(LONG(WINAPI*)(LPCWSTR,DWORD_PTR,H*))(void*)GetProcAddress(m,"PdhOpenQueryW"); auto ac=(LONG(WINAPI*)(H,LPCWSTR,DWORD_PTR,H*))(void*)GetProcAddress(m,"PdhAddEnglishCounterW"); collect=(decltype(collect))(void*)GetProcAddress(m,"PdhCollectQueryData"); arr=(decltype(arr))(void*)GetProcAddress(m,"PdhGetFormattedCounterArrayW"); if(!oq||!ac||!collect||!arr||oq(0,0,&q)) return false; wchar_t p[100]; swprintf(p,100,L"\\GPU Engine(pid_%lu_*)\\Utilization Percentage",GetCurrentProcessId()); if(ac(q,p,0,&c)){ c=0; return false; } collect(q); return true; }
  // since the last call; the busiest kind of work counts
  double read(){ if(!c||collect(q)) return -1; DWORD sz=0,n=0; arr(c,0x200,&sz,&n,0); if(!sz) return -1; std::vector<char> b(sz+64); if(arr(c,0x200,&sz,&n,(Item*)b.data())) return -1; std::map<std::wstring,double> by; bool any=false; for(DWORD i=0;i<n;i++){ auto&x=((Item*)b.data())[i]; if(x.val.status>1) continue; any=true; const wchar_t*e=wcsstr(x.name,L"engtype_"); by[e?e:L"?"]+=x.val.v; } double top=0; for(auto&[k,v]:by) top=std::max(top,v); return any?top:-1; } };
struct FrameCost{ std::atomic<u64> n{0},wait{0},capped{0}; double w0=0; bool ready=false; std::string gname="?";
  static u64 ft(const FILETIME&f){ return (u64)f.dwHighDateTime<<32|f.dwLowDateTime; }
  static u64 procCpu(){ FILETIME a,b,k,u; return GetProcessTimes(GetCurrentProcess(),&a,&b,&k,&u)?ft(k)+ft(u):0; }
  static double pcBusy(){ static u64 i0=0,t0=0; FILETIME i,k,u; if(!GetSystemTimes(&i,&k,&u)) return -1; u64 a=ft(i),t=ft(k)+ft(u); double r=t>t0&&t0?100.*(1-double(a-i0)/(t-t0)):-1; i0=a; t0=t; return r; }
  static std::map<DWORD,u64> threads(){ std::map<DWORD,u64> m; HANDLE s=CreateToolhelp32Snapshot(4,0); if(s==INVALID_HANDLE_VALUE) return m; ThreadEntry e{sizeof e}; DWORD me=GetCurrentProcessId(); for(BOOL ok=Thread32First(s,&e);ok;ok=Thread32Next(s,&e)) if(e.th32OwnerProcessID==me) if(HANDLE h=OpenThread(THREAD_QUERY_LIMITED_INFORMATION,FALSE,e.th32ThreadID)){ FILETIME a,b,k,u; if(GetThreadTimes(h,&a,&b,&k,&u)) m[e.th32ThreadID]=ft(k)+ft(u); CloseHandle(h); } CloseHandle(s); return m; }
  static u64 soundCpu(const std::map<DWORD,u64>&m){ std::lock_guard<std::mutex> g(thrMx); u64 r=0; for(auto&[t,c]:live) if(c->sound){ auto i=m.find(c->win); if(i!=m.end()) r+=i->second; } return r; }
  // everything is gathered on a thread of its own, so measuring never holds up a picture
  static DWORD WINAPI watch(void*p){ auto&s=*(FrameCost*)p; int r[4]; char cn[49]={0}; for(int i=0;i<3;i++){ __cpuid(r,0x80000002+i); memcpy(cn+i*16,r,16); } std::string cpu=cn; while(cpu.size()&&cpu.back()==' ') cpu.pop_back(); SYSTEM_INFO si; GetSystemInfo(&si); MEMORYSTATUSEX ms{sizeof ms}; GlobalMemoryStatusEx(&ms); SYSTEM_POWER_STATUS ps{}; GetSystemPowerStatus(&ps);
    note("PC: %s, %lu threads, %.1f GB memory, %s; graphics: %s",cpu.c_str(),si.dwNumberOfProcessors,ms.ullTotalPhys/1073741824.,ps.ACLineStatus==0?"on battery":"plugged in",s.gname.c_str()); GpuUse g; g.open();
    for(;;){ double t0=now(); u64 c0=procCpu(),n0=s.n,w0=s.wait,k0=s.capped; auto h0=threads(); pcBusy(); Sleep(20000); double pc=pcBusy(); double t=now(),gu=g.read(); u64 c=procCpu()-c0; auto h=threads(); double sc=std::max<double>(0,double(soundCpu(h))-double(soundCpu(h0)))/((t-t0)*1e5); u64 top=0; for(auto&[id,v]:h){ auto i=h0.find(id); top=std::max(top,v-(i==h0.end()?0:i->second)); } u64 n=s.n-n0; if(!n) continue; double f=1.0/n; char gb[40]="unknown"; if(gu>=0) snprintf(gb,40,"%.0f%% busy",std::min(gu,100.));
      std::lock_guard<std::mutex> l(logMx); printf("[%6.1f] each picture: %.1f ms = %.0f fps; graphics chip %s; busiest thread %.1f ms, all threads %.1f ms; waiting for graphics %.1f ms, for the fps cap %.1f ms; whole PC %.0f%% busy, sound threads %.0f%% of a core\n",t,(t-t0)*1e3*f,n/(t-t0),gb,top/1e4*f,c/1e4*f,(s.wait-w0)/1e3*f,(s.capped-k0)/1e3*f,pc,sc); } }
  void before(const char*(*name)()){ if(!ready){ ready=true; if(const char*q=name()) gname=q; CreateThread(0,1<<18,watch,this,0,0); } w0=now(); }
  void after(){ wait+=(u64)((now()-w0)*1e6); n++; }
}; inline FrameCost cost;
