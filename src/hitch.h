// Finds out what long frames were spent on, and keeps compiled shaders between runs
#pragma once
#include "libc.h"
struct Hitch{ u64 last=0; std::vector<u64> prev=std::vector<u64>(8192); u64 jt[256]={},jb[256]={}; double hz=0; double t0=now(); u64 c0=__rdtsc(); int shown=0; std::vector<std::pair<double,float>> ms; double jitAll=0;
  void frame(Cpu&c){ using namespace Dynarmic::A64; u64 t=__rdtsc(); double n=now(); if(n-t0<1) return; hz=(t-c0)/(n-t0); double d=last?(t-last)/hz*1e3:0; last=t; if(ms.size()<2000000) ms.push_back({n,(float)d});
    double mine=0,others=0,worst=0; u64 bm=0,bo=0; for(int i=0;i<256;i++){ u64 a=g_jit_ticks[i],b=g_jit_blocks[i]; double q=(a-jt[i])/hz*1e3; if(i==c.id){mine=q;bm=b-jb[i];} else {others+=q;bo+=b-jb[i];worst=std::max(worst,q);} jt[i]=a; jb[i]=b; }
    if(d>=40&&shown<1500){ shown++; std::vector<std::pair<double,int>> v; for(int i=0;i<(int)fnName.size();i++){ double q=(c.spent[i]-prev[i])/hz*1e3; if(q>=2) v.push_back({q,i}); } std::sort(v.rbegin(),v.rend()); std::string s; char b[160]; for(size_t i=0;i<v.size()&&i<4;i++){ snprintf(b,160," %s %.0f",fnName[v[i].second].c_str(),v[i].first); s+=b; }
      std::lock_guard<std::mutex> g(logMx); printf("[%6.1f] long frame %.0f ms: translate %.0f (%llu blocks), other threads %.0f, worst %.0f (%llu);%s\n",n,d,mine,(unsigned long long)bm,others,worst,(unsigned long long)bo,s.c_str()); }
    std::copy(c.spent.begin(),c.spent.end(),prev.begin()); }
  void summary(){ using namespace Dynarmic::A64; printf("\nframe times per 20 s: start, frames, median ms, 99%% ms, worst ms, frames over 40 ms, time lost in them s\n"); for(size_t i=0;i<ms.size();){ double a=ms[i].first; std::vector<float> v; double lost=0; int big=0; for(;i<ms.size()&&ms[i].first<a+20;i++){ v.push_back(ms[i].second); if(v.back()>40){big++;lost+=v.back()/1e3;} } std::sort(v.begin(),v.end()); printf("  %5.0f %5zu %6.1f %6.1f %7.0f %4d %6.2f\n",a,v.size(),v[v.size()/2],v[v.size()*99/100],v.back(),big,lost); }
    u64 bl=0,fl=0,tk=0; for(int i=0;i<256;i++){bl+=g_jit_blocks[i];fl+=g_jit_flushes[i];tk+=g_jit_ticks[i];} printf("translated %llu blocks in %.1f s, cache flushes %llu\n",(unsigned long long)bl,hz?tk/hz:0,(unsigned long long)fl); }
}; inline Hitch hitch;
struct ShaderCache{ FILE*f=0; std::mutex m; std::unordered_map<std::string,std::string> d; u64 hits=0,misses=0;
  void open(const std::string&p){ if((f=fopen(p.c_str(),"rb"))){ u32 h[3]; while(fread(h,4,3,f)==3&&h[0]==0x43444853&&h[1]<4096&&h[2]<(64u<<20)){ std::string k(h[1],0),v(h[2],0); if(fread(k.data(),1,h[1],f)!=h[1]||fread(v.data(),1,h[2],f)!=h[2]) break; d[k]=v; } fclose(f); } note("saved shaders: %zu",d.size());
    // rewrite once at start, so replaced or cut-off entries do not pile up
    if((f=fopen(p.c_str(),"wb"))){ for(auto&[k,v]:d) put(k,v); fflush(f); } }
  void put(const std::string&k,const std::string&v){ u32 h[3]={0x43444853,(u32)k.size(),(u32)v.size()}; fwrite(h,4,3,f); fwrite(k.data(),1,k.size(),f); fwrite(v.data(),1,v.size(),f); }
  static void set(const void*k,i64 kn,const void*v,i64 vn); static i64 get(const void*k,i64 kn,void*v,i64 vn);
}; inline ShaderCache shaders;
inline void ShaderCache::set(const void*k,i64 kn,const void*v,i64 vn){ auto&s=shaders; std::lock_guard<std::mutex> g(s.m); std::string a((char*)k,kn),b((char*)v,vn); auto it=s.d.find(a); if(it!=s.d.end()&&it->second==b) return; if(s.f){ s.put(a,b); fflush(s.f); } s.d[a]=std::move(b); }
inline i64 ShaderCache::get(const void*k,i64 kn,void*v,i64 vn){ auto&s=shaders; std::lock_guard<std::mutex> g(s.m); auto it=s.d.find(std::string((char*)k,kn)); if(it==s.d.end()){s.misses++;return 0;} s.hits++; if(vn>=(i64)it->second.size()) memcpy(v,it->second.data(),it->second.size()); return it->second.size(); }
