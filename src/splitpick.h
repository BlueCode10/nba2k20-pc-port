// Decides by itself whether the graphics commands get a thread of their own (drawsplit.h).
// First start: a short speed test. Then the matches themselves decide, for the next start; nothing changes while a game runs.
// What was decided is kept in game/drawing.txt. A line "force=on" or "force=off" there overrules everything.
#pragma once
#include "drawsplit.h"
#include "cost.h"
#include "hitch.h"
#include <thread>
namespace splitpick{
constexpr int RULES=1; inline std::string file; inline std::map<std::string,std::string> v; inline bool learn=false; inline std::mutex mx;
inline std::string get(const char*k){ auto i=v.find(k); return i==v.end()?"":i->second; }
inline void load(){ v.clear(); if(FILE*f=fopen(file.c_str(),"rb")){ char l[400]; while(fgets(l,400,f)){ std::string s=l; while(s.size()&&(s.back()=='\n'||s.back()=='\r')) s.pop_back(); size_t e=s.find('='); if(e!=std::string::npos) v[s.substr(0,e)]=s.substr(e+1); } fclose(f); } }
inline void save(){ std::string t=file+".new"; FILE*f=fopen(t.c_str(),"wb"); if(!f) return; bool ok=true; for(auto&[k,x]:v) ok&=fprintf(f,"%s=%s\r\n",k.c_str(),x.c_str())>0; ok&=fclose(f)==0; if(ok) MoveFileExA(t.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING); }
// how long a fixed piece of work takes, in ms: sums, jumps and memory, like the driver's own work. The best of several tries, so other programs do not count
inline double speedTest(){ constexpr u32 N=1<<15; /* 128 KB: in reach of every processor's second cache */ std::vector<u32> a(N); for(u32 i=0;i<N;i++) a[i]=i; u64 r=88172645463325252ull; auto rnd=[&]{ r^=r<<13; r^=r>>7; r^=r<<17; return r; }; for(u32 i=N-1;i;i--) std::swap(a[i],a[rnd()%i]); double best=1e9,all=now(); volatile u64 keep=0; for(int k=0;k<100&&(k<8||now()-all<.12);k++){ double t=now(); u32 p=0; u64 h=1; for(int i=0;i<400000;i++){ p=a[p]; h=(h^p)*0x9E3779B97F4A7C15ull; if(h>>63) h+=p; else h^=h>>29; a[(h>>20)&(N-1)]^=0; } keep=keep+h; best=std::min(best,(now()-t)*1e3); } return best; }
constexpr double FAST=2.0, SLOW=3.2; // ms: below FAST surely quick enough, above SLOW surely slow. A Ryzen 5 5600 takes about 1.1
inline std::string number(double x){ char b[40]; snprintf(b,40,"%.2f",x); return b; }
inline void pick(const std::string&dir,const char*version,int W,int H,int cap){ if(const char*e=getenv("SPLIT")){ split::on=atoi(e)!=0; note("drawing: commands on their own thread: %s (test)",split::on?"yes":"no"); return; }
  file=dir+"/drawing.txt"; load(); std::string f=get("force"); if(f=="on"||f=="off"){ split::on=f=="on"; note("drawing: commands on their own thread: %s (force line in drawing.txt)",split::on?"yes":"no"); return; }
  SYSTEM_INFO si; GetSystemInfo(&si); int threads=(int)si.dwNumberOfProcessors; if(const char*e=getenv("PICK_THREADS")) threads=atoi(e); DISPLAY_DEVICEA d{}; d.cb=sizeof d; std::string gpu="?"; for(DWORD i=0;EnumDisplayDevicesA(0,i,&d,0);i++) if(d.StateFlags&DISPLAY_DEVICE_PRIMARY_DEVICE){ gpu=d.DeviceString; break; }
  char k[300]; snprintf(k,300,"%d, %dx%d, cap %d, %d threads, %s",RULES,W,H,cap,threads,gpu.c_str()); std::string why; learn=true;
  if(get("running")=="1"){ v.erase("running"); v["crashed"]=version; } if(get("crashed").size()&&get("crashed")!=version) v.erase("crashed");
  if(get("for")!=k){ for(auto n:{"use","settled","off_fps","on_fps","why","speed_ms"}) v.erase(n); v["for"]=k; }
  if(threads<4){ split::on=false; learn=false; why="fewer than 4 processor threads"; }
  else if(get("crashed").size()){ split::on=false; learn=false; why="the game ended unexpectedly the last time it was on"; }
  else if(get("use").size()){ split::on=get("use")=="on"; why=get("why"); }
  else { double t=now(),ms=speedTest(); if(const char*e=getenv("PICK_SPEED")) ms=atof(e); split::on=ms>SLOW; why=ms>SLOW?"speed test: slow processor":ms<FAST?"speed test: fast processor":"speed test: in between, the first match decides"; v["speed_ms"]=number(ms); note("drawing: speed test %.2f ms (fast below %.1f, slow above %.1f), took %.0f ms",ms,FAST,SLOW,(now()-t)*1e3); v["use"]=split::on?"on":"off"; v["why"]=why; }
  if(split::on) v["running"]="1"; save(); note("drawing: commands on their own thread: %s (%s)",split::on?"yes":"no",why.c_str()); }
// the game was closed the normal way
inline void closed(){ std::lock_guard<std::mutex> g(mx); if(v.erase("running")) save(); }
struct Part{ double fps,draw,cmd,age; }; // ms of work per picture
inline void decide(std::vector<Part> p,int cap){ auto mid=[&](double Part::*m){ std::vector<double> x; for(auto&q:p) x.push_back(q.*m); std::sort(x.begin(),x.end()); return x[x.size()/2]; }; double fps=mid(&Part::fps),draw=mid(&Part::draw),cmd=mid(&Part::cmd),pic=1e3/fps,goal=cap?cap:60,age=mid(&Part::age),gpu=cost.gpu; std::lock_guard<std::mutex> g(mx); std::string was=get("use"),use=was,why; bool settled=get("settled")=="1"; double off=atof(get("off_fps").c_str());
  if(!split::on){ bool slow=fps<goal*.9,limit=draw>pic*.65,chip=gpu>85; if(settled) why=get("why"); else if(slow&&limit&&!chip){ use="on"; why="matches ran at "+number(fps)+" fps, held back by drawing"; v["off_fps"]=number(fps); }
    else { use="off"; v["settled"]="1"; settled=true; why=!slow?"matches run at full speed":chip?"the graphics chip is the limit":"drawing is not the limit"; } if(off>0&&get("on_fps").size()){ double on=atof(get("on_fps").c_str()); use=on>=fps*1.03?"on":"off"; why="compared in matches: "+number(on)+" fps with, "+number(fps)+" without"; v["settled"]="1"; } }
  else { if(settled) why=get("why"); else if(off>0){ use=fps>=off*1.03?"on":"off"; v["settled"]="1"; why="compared in matches: "+number(fps)+" fps with, "+number(off)+" without"; }
    else if(draw+cmd>pic*1.05){ use="on"; v["settled"]="1"; why="one thread alone could not keep up in matches"; } // no slower trial needed: both jobs together take longer than a picture
    else { use="off"; why="to be compared in the next match"; v["on_fps"]=number(fps); v["off_fps"]=number(fps); } }
  v["use"]=use; v["why"]=why; save(); note("drawing: measured in matches: %.1f fps, drawing %.1f ms and its commands %.1f ms of %.1f ms per picture, graphics chip %.0f%% busy, handed over %.1f ms after the game began it. Next start: %s (%s)",fps,draw,cmd,pic,gpu,age,use=="on"?"own thread":"one thread",why.c_str()); }
// how much of the PC other programs used since the last call, in percent
inline double others(){ static u64 i0=0,t0=0,p0=0; FILETIME i,k,u; if(!GetSystemTimes(&i,&k,&u)) return 0; u64 a=FrameCost::ft(i),t=FrameCost::ft(k)+FrameCost::ft(u),p=FrameCost::procCpu(); double x=t0&&t>t0?100.*(double(t-t0)-double(a-i0)-double(p-p0))/double(t-t0):0; i0=a; t0=t; p0=p; return std::max(0.,x); }
// once per picture on the drawing thread. jobs: pieces of clothing worked out so far; many of them only in matches
inline void picture(u64 jobs,int cap){ static double t0=0,last=0,gap=0; static int n=0,seen=0; static u64 a0=0,g0=0,j0=0,d0=0,w0=0,s0=0,q0=0; static HANDLE me=0,wk=0; static std::vector<Part> parts; static bool done=false; if(!learn||done) return; double t=now(); gap=std::max(gap,t-last); last=t; n++; if(t-t0<5) return;
  auto cpu=[](HANDLE h)->u64{ FILETIME a,b,k,u; return h&&GetThreadTimes(h,&a,&b,&k,&u)?FrameCost::ft(k)+FrameCost::ft(u):0; }; if(!me) me=OpenThread(THREAD_QUERY_LIMITED_INFORMATION,FALSE,GetCurrentThreadId()); if(!wk&&split::workId) wk=OpenThread(THREAD_QUERY_LIMITED_INFORMATION,FALSE,split::workId); double other=others(); u64 a=split::ageUs,g=split::aged,d=cpu(me),w=cpu(wk),s=split::spunDraw,q=split::spunWork; double hz=hitch.hz>0?hitch.hz:3e9; static const double scale=getenv("PICK_SCALE")?atof(getenv("PICK_SCALE")):1; /* test: a processor made slower by pausing */
  if(t0>0&&n>5&&gap<1.5&&double(jobs-j0)/n>=4){ Part p{n/(t-t0),std::max(0.,((d-d0)/1e4-(s-s0)/hz*1e3)/n),std::max(0.,((w-w0)/1e4-(q-q0)/hz*1e3)/n),g>g0?(a-a0)/1e3/(g-g0):0}; p.draw*=scale; p.cmd*=scale; static const double from=getenv("PICK_FROM")?atof(getenv("PICK_FROM")):0; if(++seen>1&&t>=from&&other<25) parts.push_back(p); /* not while other programs keep the PC busy */ /* the first one still loads things */ if(getenv("PICK_LOG")) note("drawing: match part %d: %.1f fps, drawing %.1f, commands %.1f ms, other programs %.0f%%",seen,p.fps,p.draw,p.cmd,other); } else if(getenv("PICK_LOG")) note("drawing: not a match: %d pictures, longest %.0f ms, clothes %.1f per picture",n,gap*1e3,double(jobs-j0)/n);
  static const size_t need=getenv("PICK_PARTS")?atoi(getenv("PICK_PARTS")):20; if(parts.size()>=need){ done=true; std::thread([p=parts,cap]{ decide(p,cap); }).detach(); } a0=a; g0=g; t0=t; n=0; gap=0; j0=jobs; d0=d; w0=w; s0=s; q0=q; }
}
