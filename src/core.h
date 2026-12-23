// Core of the native loader: ELF loading, host-function calls and one ARM64 JIT per thread.
// Guest addresses ARE host addresses, so host functions can use game pointers directly.
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <functional>
#include <atomic>
#include <mutex>
#include <algorithm>
#include <tuple>
#include <x86intrin.h>
#include "dynarmic/interface/A64/a64.h"
#include "dynarmic/interface/exclusive_monitor.h"
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t; using i32=int32_t; using i64=int64_t;
namespace A=Dynarmic::A64;
namespace Dynarmic::Backend::X64{ extern bool g_protect_whole_cache; } namespace Dynarmic::A64{ extern std::atomic<u64> g_jit_ticks[256],g_jit_blocks[256],g_jit_flushes[256]; }
inline const bool g_exact=getenv("EXACT_MATH")!=nullptr; // the slower, bit-exact maths
struct Cpu; using Fn=std::function<void(Cpu&)>;
inline std::vector<Fn> fns; inline std::vector<std::string> fnName; inline std::unordered_map<std::string,u64> stubOf; inline u8* stubMem; inline std::mutex stubMx;
inline u64 calls[8192]; inline bool quick[8192];
struct Lib{ std::string name; u8* base; u64 size; std::vector<u8> file; std::map<u64,u64> dyn; std::unordered_map<std::string,u64> exp; u64 phdr; int phnum; };
inline std::vector<Lib*> libs; inline std::vector<std::pair<u64,std::string>> syms;
inline double now(){ static LARGE_INTEGER f,s; LARGE_INTEGER t; if(!f.QuadPart){QueryPerformanceFrequency(&f);QueryPerformanceCounter(&s);} QueryPerformanceCounter(&t); return double(t.QuadPart-s.QuadPart)/f.QuadPart; }
inline std::string where(u64 a){
  char b[700]; for(auto l:libs) if(a>=(u64)l->base&&a<(u64)l->base+l->size){ auto it=std::upper_bound(syms.begin(),syms.end(),std::make_pair(a,std::string("\x7f"))); std::string n=it==syms.begin()?"?":std::prev(it)->second; u64 o=it==syms.begin()?0:a-std::prev(it)->first;
    snprintf(b,700,"%s+%llx %.300s+%llx",l->name.substr(3,7).c_str(),(unsigned long long)(a-(u64)l->base),n.c_str(),(unsigned long long)o); return b; }
  if(stubMem&&a>=(u64)stubMem&&a<(u64)stubMem+fnName.size()*8) return "host:"+fnName[(a-(u64)stubMem)/8];
  snprintf(b,60,"%llx",(unsigned long long)a); return b; }
inline void noKernel(Cpu&c);
inline u64 stub(const std::string&n,Fn f){ std::lock_guard<std::mutex> g(stubMx); auto it=stubOf.find(n); if(it!=stubOf.end()){ if(f) fns[(it->second-(u64)stubMem)/8]=f; return it->second; }
  if(!stubMem){ stubMem=(u8*)VirtualAlloc(0,65536,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE); fns.reserve(8192); fnName.reserve(8192); fns.push_back(noKernel); fnName.push_back("<kernel>"); ((u32*)stubMem)[0]=0xD4000001; ((u32*)stubMem)[1]=0xD65F03C0;} u32 i=fns.size(); if(i>=8192) abort(); fns.push_back(f); fnName.push_back(n); u32* p=(u32*)(stubMem+i*8); p[0]=0xD4000001|(i<<5); p[1]=0xD65F03C0; return stubOf[n]=(u64)p; }
inline bool readable(u64 a,size_t n=1){ MEMORY_BASIC_INFORMATION m; return VirtualQuery((void*)a,&m,sizeof m)&&m.State==MEM_COMMIT&&!(m.Protect&(PAGE_NOACCESS|PAGE_GUARD)); }
inline Dynarmic::ExclusiveMonitor* mon(){ static Dynarmic::ExclusiveMonitor m(256); return &m; }
inline std::atomic<int> nextCpu{0}; inline std::mutex idMx; inline std::vector<int> freeIds;
inline std::function<void(Cpu&,const std::string&)> onFault;
inline std::mutex allMx; inline std::vector<Cpu*> allCpus; void flushCode(u64 a,u64 n);
struct Cpu final: A::UserCallbacks{
  std::unique_ptr<A::Jit> jit; u64 tp=0; u8* stack=0; size_t stackSize; int id; bool dead=false; std::unique_ptr<Cpu> nested; std::map<u32,u64> spec; u8 tls[4096]; i32 err=0; u64 tid=0; std::vector<u64> spent=std::vector<u64>(8192); Cpu* parent=0; std::vector<u64> count=std::vector<u64>(8192); volatile int in=-1; DWORD win=0; bool sound=false; /* one of the threads that make the sound */ u64 role=0; std::vector<u64>* todo=0; size_t todoAt=0;
  Cpu(size_t ss=1<<20,size_t cache=48<<20):stackSize(ss){
    { std::lock_guard<std::mutex> g(idMx); if(freeIds.size()){id=freeIds.back();freeIds.pop_back();} else id=nextCpu++; }
    stack=(u8*)VirtualAlloc(0,ss,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE); memset(tls,0,sizeof tls); tp=(u64)tls+512; *(u64*)(tp+0x28)=0x1122334455667700;
    A::UserConfig c; c.callbacks=this; c.processor_id=id; c.global_monitor=mon(); c.tpidr_el0=&tp; c.tpidrro_el0=&tp; c.fastmem_pointer=0; c.fastmem_address_space_bits=64; c.silently_mirror_fastmem=false; c.fastmem_exclusive_access=true; c.enable_cycle_counting=false; c.wall_clock_cntpct=true; c.code_cache_size=cache; c.cntfrq_el0=10000000; c.define_unpredictable_behaviour=true;
    if(!g_exact){ using O=Dynarmic::OptimizationFlag; c.unsafe_optimizations=true; c.optimizations=Dynarmic::all_safe_optimizations|O::Unsafe_InaccurateNaN|O::Unsafe_ReducedErrorFP; if(!getenv("NO_UNFUSE")) c.optimizations=c.optimizations|O::Unsafe_UnfuseFMA; } // on processors without FMA (Apollo Lake etc.) a multiply-add becomes multiply then add, instead of a slow exact routine; processors with FMA are not affected // no ARM-style NaN checks after every calculation
    jit=std::make_unique<A::Jit>(c); std::lock_guard<std::mutex> g(allMx); allCpus.push_back(this); }
  ~Cpu(){ { std::lock_guard<std::mutex> g(allMx); allCpus.erase(std::find(allCpus.begin(),allCpus.end(),this)); } for(int i=0;i<8192;i++) calls[i]+=count[i]; jit.reset(); VirtualFree(stack,0,MEM_RELEASE); std::lock_guard<std::mutex> g(idMx); freeIds.push_back(id); }
  u64 x(int i){return jit->GetRegister(i);} void x(int i,u64 v){jit->SetRegister(i,v);}
  void fault(const std::string&m){ if(onFault) onFault(*this,m); dead=true; jit->HaltExecution(); }
  template<class T> T rd(u64 a){ if(dead||!readable(a)){ if(!dead){char b[60];snprintf(b,60,"bad read at %llx",(unsigned long long)a);fault(b);} return T{}; } T v; memcpy(&v,(void*)a,sizeof v); return v; }
  template<class T> void wr(u64 a,T v){ if(dead||!readable(a)){ if(!dead){char b[60];snprintf(b,60,"bad write at %llx",(unsigned long long)a);fault(b);} return; } memcpy((void*)a,&v,sizeof v); }
  std::optional<u32> MemoryReadCode(u64 a)override{ bool ok=a>=(u64)stubMem&&a<(u64)stubMem+65536; for(auto l:libs) if(a>=(u64)l->base&&a<(u64)l->base+l->size) ok=true; if(!ok&&!readable(a)) return std::nullopt; return *(u32*)a; }
  u8 MemoryRead8(u64 a)override{return rd<u8>(a);} u16 MemoryRead16(u64 a)override{return rd<u16>(a);} u32 MemoryRead32(u64 a)override{return rd<u32>(a);} u64 MemoryRead64(u64 a)override{return rd<u64>(a);} A::Vector MemoryRead128(u64 a)override{return rd<A::Vector>(a);}
  void MemoryWrite8(u64 a,u8 v)override{wr(a,v);} void MemoryWrite16(u64 a,u16 v)override{wr(a,v);} void MemoryWrite32(u64 a,u32 v)override{wr(a,v);} void MemoryWrite64(u64 a,u64 v)override{wr(a,v);} void MemoryWrite128(u64 a,A::Vector v)override{wr(a,v);}
  bool MemoryWriteExclusive8(u64 a,u8 v,u8 e)override{return __sync_bool_compare_and_swap((u8*)a,e,v);} bool MemoryWriteExclusive16(u64 a,u16 v,u16 e)override{return __sync_bool_compare_and_swap((u16*)a,e,v);} bool MemoryWriteExclusive32(u64 a,u32 v,u32 e)override{return __sync_bool_compare_and_swap((u32*)a,e,v);} bool MemoryWriteExclusive64(u64 a,u64 v,u64 e)override{return __sync_bool_compare_and_swap((u64*)a,e,v);}
  bool MemoryWriteExclusive128(u64 a,A::Vector v,A::Vector e)override{ __int128 x,y; memcpy(&x,e.data(),16); memcpy(&y,v.data(),16); return __sync_bool_compare_and_swap((__int128*)a,x,y); }
  void InterpreterFallback(u64 pc,size_t)override{ if((*(u32*)pc&~31u)==0xD53BE040){ *(u32*)pc^=0x60; flushCode(pc,4); jit->SetPC(pc); return; } if((*(u32*)pc&~31u)==0xD53BE020){ flushCode(pc,4); jit->SetPC(pc); return; } /* another thread already switched it */ /* virtual counter: use the physical one, it is the same here */ char b[60]; snprintf(b,60,"instruction not supported %08x",*(u32*)pc); fault(b); }
  void CallSVC(u32 n)override{ count[n]++; if(quick[n]){ fns[n](*this); return; } u64 t=__rdtsc(); int was=in; in=n; fns[n](*this); in=was; spent[n]+=__rdtsc()-t; }
  void ExceptionRaised(u64 pc,A::Exception e)override{ if(e==A::Exception::Yield){SwitchToThread();return;} if((int)e>=3&&(int)e<=6) return; char b[80]; snprintf(b,80,"CPU exception %d",(int)e); jit->SetPC(pc); fault(b); }
  void InstructionCacheOperationRaised(A::InstructionCacheOperation o,u64 a)override{ if(o==A::InstructionCacheOperation::InvalidateByVAToPoU) flushCode(a&~63ull,64); }
  void AddTicks(u64)override{} u64 GetTicksRemaining()override{return ~0ull>>1;} u64 GetCNTPCT()override{return u64(now()*1e7);}
  std::vector<u64> trace(int n=14){ std::vector<u64> o{jit->GetPC(),x(30)}; u64 fp=x(29); for(int i=0;i<n&&fp&&!(fp&7)&&readable(fp);i++){ o.push_back(*(u64*)(fp+8)); fp=*(u64*)fp; } return o; }
  u64 run(u64 f,std::initializer_list<u64> a={}){ static u64 ret=stub("<return>",[](Cpu&c){c.jit->HaltExecution();}); int i=0; for(u64 v:a) x(i++,v); jit->SetSP(((u64)stack+stackSize-256)&~15ull); x(30,ret); x(29,0); jit->SetPC(f);
    for(;;){ jit->Run(); if(dead) break; u64 p=jit->GetPC(); if(p==ret+4||p==ret) break; } return x(0); }
  // call back into game code from inside a host function
  u64 call(u64 f,std::initializer_list<u64> a){ if(!nested){ nested=std::make_unique<Cpu>(256<<10,16<<20); nested->parent=this; } nested->tp=tp; nested->tid=tid; return nested->run(f,a); }
};
// game code was changed while running: every thread forgets its translation of it
inline void flushCode(u64 a,u64 n){ std::lock_guard<std::mutex> g(allMx); for(auto c:allCpus) c->jit->InvalidateCacheRange(a,n); }
inline void noKernel(Cpu&c){ c.fault("direct kernel call "+std::to_string(c.x(8))); }
// ---- automatic argument passing from the ARM64 calling convention
struct ArgPos{int i=0,f=0,s=0;};
template<class T> T arg(Cpu&c,ArgPos&p){
  if constexpr(std::is_same_v<T,float>){ u32 v; if(p.f<8) v=(u32)c.jit->GetVector(p.f++)[0]; else v=*(u32*)(c.jit->GetSP()+8*p.s++); float r; memcpy(&r,&v,4); return r; }
  else if constexpr(std::is_same_v<T,double>){ u64 v; if(p.f<8) v=c.jit->GetVector(p.f++)[0]; else v=*(u64*)(c.jit->GetSP()+8*p.s++); double r; memcpy(&r,&v,8); return r; }
  else { u64 v=p.i<8?c.x(p.i++):*(u64*)(c.jit->GetSP()+8*p.s++); if constexpr(std::is_pointer_v<T>) return (T)v; else return (T)v; } }
template<class R> void retv(Cpu&c,R r){ if constexpr(std::is_same_v<R,float>){u32 v;memcpy(&v,&r,4);c.jit->SetVector(0,{v,0});} else if constexpr(std::is_same_v<R,double>){u64 v;memcpy(&v,&r,8);c.jit->SetVector(0,{v,0});} else if constexpr(std::is_pointer_v<R>) c.x(0,(u64)r); else if constexpr(sizeof(R)<=4) c.x(0,(u32)r); else c.x(0,(u64)r); }
template<class R,class...P> Fn wrap(R(*f)(P...)){ return [f](Cpu&c){ ArgPos p; std::tuple<P...> t{arg<P>(c,p)...}; if constexpr(std::is_void_v<R>) std::apply(f,t); else retv<R>(c,std::apply(f,t)); }; }
inline thread_local Cpu* me=nullptr;
template<class F> void def(const char*n,F f){ if constexpr(std::is_convertible_v<F,void(*)(Cpu&)>) stub(n,Fn((void(*)(Cpu&))f)); else stub(n,wrap(+f)); }
// ---- ELF
inline Lib* loadLib(const std::string&path,const std::string&name){
  FILE*f=fopen(path.c_str(),"rb"); if(!f){printf("cannot open %s\n",path.c_str());exit(1);} auto l=new Lib; l->name=name; fseek(f,0,SEEK_END); l->file.resize(ftell(f)); fseek(f,0,SEEK_SET); fread(l->file.data(),1,l->file.size(),f); fclose(f); u8*d=l->file.data();
  u64 po=*(u64*)(d+0x20); int es=*(u16*)(d+0x36),pn=*(u16*)(d+0x38); u64 end=0; auto P=[&](int i){return d+po+i*es;}; l->phnum=pn;
  for(int i=0;i<pn;i++) if(*(u32*)P(i)==1) end=std::max(end,*(u64*)(P(i)+16)+*(u64*)(P(i)+40)); l->size=(end+0xffff)&~0xffffull; l->base=(u8*)VirtualAlloc(0,l->size,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE); l->phdr=(u64)(d+po); for(int i=0;i<pn;i++) if(*(u32*)P(i)==1){ u64 o=*(u64*)(P(i)+8); if(po>=o&&po+(u64)pn*es<=o+*(u64*)(P(i)+32)) l->phdr=(u64)l->base+*(u64*)(P(i)+16)+po-o; } /* the table can sit anywhere in the file */
  for(int i=0;i<pn;i++) if(*(u32*)P(i)==1) memcpy(l->base+*(u64*)(P(i)+16),d+*(u64*)(P(i)+8),*(u64*)(P(i)+32));
  for(int i=0;i<pn;i++) if(*(u32*)P(i)==2) for(u64*q=(u64*)(l->base+*(u64*)(P(i)+16));q[0];q+=2) l->dyn[q[0]]=q[1];
  u8*b=l->base; u32 n=((u32*)(b+l->dyn[4]))[1]; const char*st=(char*)b+l->dyn[5];
  for(u32 i=0;i<n;i++){ u8*s=b+l->dyn[6]+24*i; u16 shn=*(u16*)(s+6); int bind=s[4]>>4; if(shn&&(bind==1||bind==2)){ u64 v=(u64)b+*(u64*)(s+8); l->exp[st+*(u32*)s]=v; if((s[4]&15)==2) syms.push_back({v,st+*(u32*)s}); } }
  libs.push_back(l); return l; }
inline std::unordered_map<std::string,u64> dataSym, aliasSym; inline std::vector<std::string> unresolved;
inline void relocate(){ std::sort(syms.begin(),syms.end());
  for(auto l:libs) for(auto [ta,ts]:{std::pair<u64,u64>{7,8},{0x17,2}}){ if(!l->dyn.count(ta)) continue; u8*b=l->base; const char*st=(char*)b+l->dyn[5];
    for(i64*r=(i64*)(b+l->dyn[ta]),*e=(i64*)((u8*)r+l->dyn[ts]);r<e;r+=3){ u32 t=(u32)r[1],si=(u64)r[1]>>32; u64 v;
      if(t==1027) v=(u64)b+r[2]; else { u8*s=b+l->dyn[6]+24*si; std::string n=st+*(u32*)s; v=0; bool ok=false; if(aliasSym.count(n)){v=aliasSym[n];ok=true;} for(auto k:libs) if(!ok&&k->exp.count(n)){v=k->exp[n];ok=true;} if(!ok&&dataSym.count(n)){v=dataSym[n];ok=true;}
        if(!ok){ if(!stubOf.count(n)){ if((s[4]>>4)==2){ *(u64*)(b+r[0])=0; continue; } unresolved.push_back(n); stub(n,[n](Cpu&c){ static std::mutex m; static std::map<std::string,int> seen; { std::lock_guard<std::mutex> g(m); if(!seen[n]++) printf("[%6.1f] not written yet: %s from %s\n",now(),n.c_str(),where(c.x(30)).c_str()); } c.x(0,0); }); } v=stubOf[n]; }
        v+=r[2]; }
      *(u64*)(b+r[0])=v; } } }
