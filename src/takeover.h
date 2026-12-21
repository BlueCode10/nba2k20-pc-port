// R3 starts Takeover. On the phone only a tap on the TAKEOVER badge does; this calls the badge's own function, under the badge's own conditions
#pragma once
#include "cloth.h"
#include "pad.h"
#include <set>
struct Takeover{ u64 self=0,start=0,paused=0,rescale=0; float size=getenv("TAKEOVER_SCALE")?(float)atof(getenv("TAKEOVER_SCALE")):0.7f; // the phone-sized TAKEOVER panel (top right) is drawn at 70% on PC
  void install(Lib*g){ auto f=[&](const char*n){ auto i=g->exp.find(n); return i==g->exp.end()?u64(0):u64(i->second); }; u64 get=f("_ZN15TakeoverOverlay11GetInstanceEv"); start=f("_ZN15TakeoverOverlay16ActivateTakeoverEv"); paused=f("_Z13Game_IsPausedv"); rescale=f("_ZN13GOOEY_OVERLAY11UpdateScaleEv"); if(getenv("TO_DEBUG")) printf("takeover: get %llx start %llx rescale %llx\n",(unsigned long long)get,(unsigned long long)start,(unsigned long long)rescale); if(!get||!start||!paused) return;
    u32 a=*(u32*)get,b=*(u32*)(get+4); if((a&0x9f00001f)!=0x90000000||(b&0xffc003ff)!=0x91000000) return; /* adrp x0 / add x0,x0,#n */ long long pg=(long long)((u64)((a>>5&0x7ffff)<<2|(a>>29&3))<<43)>>31; self=(get&~0xfffull)+pg+(b>>10&0xfff);
    Cloth::before(g,"_ZN13GOOEY_OVERLAY14UpdateInternalEf",[this](Cpu&c){ if(getenv("TO_DEBUG")){ static std::set<u64> seen; if(seen.insert(c.x(0)).second) printf("[%6.1f] overlay %llx vt %llx scale %.2f%s\n",now(),(unsigned long long)c.x(0),(unsigned long long)*(u64*)c.x(0),*(float*)(c.x(0)+0x50),c.x(0)==self?" TAKEOVER":""); } if(c.x(0)==self){ shrink(c); tick(c); } }); }
  void shrink(Cpu&c){ if(!rescale||size<=0) return; float&k=*(float*)(self+0x50); if(k==size) return; static int n=0; if(n++<3) printf("[%6.1f] Takeover panel: size %.2f -> %.2f\n",now(),k,size); k=size; c.call(rescale,{self}); }
  void tick(Cpu&c){ double t=pad?pad->r3.load():0; if(!t) return; auto i=[&](int o){ return *(u32*)(self+o); }; bool ready=i(0x1d8)&&*(u64*)(self+0x1e8)&&i(0x1e4)&&!i(0x1e0); // shown, meter full, not running
    if(now()-t>.4){ pad->r3=0; return; } if(!ready||(c.call(paused,{})&1)) return; pad->r3=0; c.call(start,{self}); note("Takeover: started with R3"); }
}; inline Takeover takeover;
