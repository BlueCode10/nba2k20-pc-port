// The game works out every player's clothes one after another on its main thread. Here they are done side by side on spare cores;
// the main thread waits for them before a frame is handed to the graphics thread, or before the same clothes are touched again.
#pragma once
#include "libc.h"
#include <condition_variable>
#include <deque>
#include <thread>
struct Cloth{ struct Job{ u64 req,mesh; }; std::mutex m; std::condition_variable go,idle; std::deque<Job> q; std::multiset<u64> busy; std::atomic<int> pending{0}; u64 sim=0,build=0,jobs=0; double waited=0; int n=0;
  static DWORD WINAPI work(void*p){ auto&s=*(Cloth*)p; auto c=std::make_unique<Cpu>(2<<20,32<<20); me=c.get(); c->role=1000; c->win=GetCurrentThreadId(); { std::lock_guard<std::mutex> g(thrMx); static u64 k=1000; c->tid=k++; live[c->tid]=c.get(); } while(warm.step(*c));
    for(;;){ Job j; { std::unique_lock<std::mutex> l(s.m); s.go.wait(l,[&]{return s.q.size();}); j=s.q.front(); s.q.pop_front(); } c->run(s.sim,{j.req}); if(*(u64*)(j.req+0x18)) c->run(s.build,{j.req}); { std::lock_guard<std::mutex> l(s.m); s.busy.erase(s.busy.find(j.mesh)); s.pending--; } s.idle.notify_all(); } }
  void add(u64 req){ u64 mesh=*(u64*)req; waitMesh(mesh); { std::lock_guard<std::mutex> l(m); q.push_back({req,mesh}); busy.insert(mesh); pending++; jobs++; } go.notify_one(); }
  void waitAll(){ if(!pending) return; double t=now(); for(int i=0;i<2000&&pending;i++) _mm_pause(); std::unique_lock<std::mutex> l(m); idle.wait(l,[&]{return !pending;}); waited+=now()-t; }
  void waitMesh(u64 a){ if(!pending) return; std::unique_lock<std::mutex> l(m); if(busy.count(a)) idle.wait(l,[&]{return !busy.count(a);}); }
  // runs f, then carries on with the game's own function
  static void before(Lib*g,const char*name,Fn f){ auto it=g->exp.find(name); if(it==g->exp.end()) return; static u8*mem=(u8*)VirtualAlloc(0,4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE); static int k=0; u32*p=(u32*)(mem+32*k++); p[0]=*(u32*)stub(std::string("before:")+name,f); p[1]=0x58000070; p[2]=0xD61F0200; p[3]=0xD503201F; *(u64*)(p+4)=it->second; aliasSym[name]=(u64)p; }
  void install(Lib*g){ const char*S="_Z24ClothMesh_ProcessRequestRK24CLOTHMESH_UPDATE_REQUEST",*B="_Z27ClothMesh_BuildVertexBufferRK24CLOTHMESH_UPDATE_REQUEST",*E="_Z17VCScreen_EndFramev"; int hw=std::thread::hardware_concurrency(); if(getenv("NO_CLOTH")||hw<4||!g->exp.count(S)||!g->exp.count(B)||!g->exp.count(E)) return; n=std::clamp(hw/2-2,1,4); sim=g->exp[S]; build=g->exp[B];
    aliasSym[S]=stub("cloth",[this](Cpu&c){ add(c.x(0)); }); aliasSym[B]=stub("cloth buffer",[](Cpu&){}); // the helper does both
    for(auto k:{E,"_Z19VCScreen_RenderSyncv","_Z37VCScreen_BlockWhileFrameNumberIsInUsej","_Z41ClothThread_BlockUntilFrameNumberCompletej"}) before(g,k,[this](Cpu&){ waitAll(); });
    for(auto k:{"_Z24PlayerCloth_UpdateJerseyP18PLAYERCLOTH_JERSEYffP6matrix","_Z24PlayerCloth_UpdateShortsP18PLAYERCLOTH_SHORTSffPK6matrix","_Z23PlayerCloth_ResetJerseyP18PLAYERCLOTH_JERSEYPK6matrix","_Z23PlayerCloth_ResetShortsP18PLAYERCLOTH_SHORTSPK6matrix"}) before(g,k,[this](Cpu&c){ if(c.x(0)) waitMesh(*(u64*)c.x(0)); }); }
  void start(){ for(int i=0;i<n;i++) CreateThread(0,1<<20,work,this,0,0); }
}; inline Cloth cloth;
