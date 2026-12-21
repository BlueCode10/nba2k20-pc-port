// Translates game code ahead of time, in moments when a thread would only be waiting. Which code each thread used is remembered in blocks.bin.
#pragma once
#include "core.h"
#include <set>
namespace Dynarmic::A64{ extern void (*g_on_block)(void*,u64); }
struct Warm{ std::mutex m; std::map<u64,std::vector<u64>> load; struct Seen{ std::unordered_map<u64,bool> has; std::vector<u64> order; }; std::map<u64,Seen> seen; u64 done=0; std::string path; u64 key=0; const bool off=getenv("NO_WARM")!=nullptr; static constexpr u64 MAXN=260000,MAGIC=0x324B4C42;
  static u64 pack(u64 l){ u64 pc=l<<8>>8; for(size_t i=0;i<libs.size();i++) if(pc>=(u64)libs[i]->base&&pc<(u64)libs[i]->base+libs[i]->size) return (l&0xFF00000000000000ull)|u64(i+1)<<40|(pc-(u64)libs[i]->base); return 0; }
  static u64 unpack(u64 e){ u64 i=(e>>40&255),o=e&0xFFFFFFFFFFull; if(i<1||i>libs.size()||(o&3)||o>=libs[i-1]->size||(e>>57&1)) return 0; return (e&0xFF00000000000000ull)|((u64)libs[i-1]->base+o); }
  static void on(void*cb,u64 l);
  void open(const std::string&p){ path=p; for(auto l:libs) key=key*1000003+l->file.size(); Dynarmic::A64::g_on_block=on; FILE*f=fopen(p.c_str(),"rb"); if(!f) return; u64 h[2],r[2]; size_t n=0; if(fread(h,8,2,f)==2&&h[0]==MAGIC&&h[1]==key) while(fread(r,8,2,f)==2&&r[1]<=MAXN){ std::vector<u64> v(r[1]); if(fread(v.data(),8,r[1],f)!=r[1]) break; n+=v.size(); load[r[0]]=std::move(v); } fclose(f); printf("[%6.1f] code to prepare: %zu pieces\n",now(),n); }
  void save(){ if(path.empty()) return; std::lock_guard<std::mutex> g(m); std::string t=path+".new"; FILE*f=fopen(t.c_str(),"wb"); if(!f) return; bool ok=true; u64 h[2]={MAGIC,key}; ok&=fwrite(h,8,2,f)==2; std::set<u64> roles; for(auto&[r,v]:load) roles.insert(r); for(auto&[r,v]:seen) roles.insert(r);
    for(u64 r:roles){ std::vector<u64> v=load[r]; std::unordered_map<u64,bool> had; for(u64 e:v) had[e]=true; for(u64 e:seen[r].order) if(!had.count(e)&&v.size()<MAXN) v.push_back(e); u64 q[2]={r,v.size()}; ok&=fwrite(q,8,2,f)==2&&fwrite(v.data(),8,v.size(),f)==v.size(); }
    ok&=fclose(f)==0; if(ok) MoveFileExA(t.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING); else DeleteFileA(t.c_str()); }
  // one piece; false when there is nothing left to do
  bool step(Cpu&c){ if(off||!c.role||c.parent) return false; if(!c.todo){ std::lock_guard<std::mutex> g(m); c.todo=&load[c.role]; } auto&v=*c.todo; if(c.todoAt>=v.size()) return false; u64 l=unpack(v[c.todoAt++]); if(l&&!c.jit->Translate(l)) c.todoAt=v.size(); if(c.todoAt==v.size()) printf("[%6.1f t%d] code prepared: %zu pieces\n",now(),c.id,v.size()); return true; }
}; inline Warm warm;
inline void Warm::on(void*cb,u64 l){ Cpu*c=static_cast<Cpu*>(static_cast<A::UserCallbacks*>(cb)); if(!c->role||c->parent) return; if(u64 e=pack(l)){ std::lock_guard<std::mutex> g(warm.m); auto&s=warm.seen[c->role]; if(!s.has[e]){ s.has[e]=true; s.order.push_back(e); } } }
inline void warmFor(double until){ if(me) while(now()<until&&warm.step(*me)); }
