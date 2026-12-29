// F11 changes between window and fullscreen, and those have different shapes. The game takes its shape once, when it starts, but its cameras and
// menus ask for the size of the picture again every time they draw. So the picture itself is made new at the new size, between two frames.
#pragma once
#include "cloth.h"
#include "screen.h"
struct Reshape{
  struct Rec{ bool rb; u32 id; int level; u32 a,b,c; }; // the game's full-size pictures: texture (a=kind, b=format, c=type) or render buffer (a=kind)
  std::vector<Rec> recs; std::mutex mx; std::atomic<int> want{0},gl{0}; u64 backBuffer=0,sync=0,dpy=0,conf=0; u8*D=0; int from=0,first=0; bool on=false;
  template<class F> static F fn(HMODULE m,const char*n){ return (F)(void*)GetProcAddress(m,n); }
  static HMODULE G(){ return GetModuleHandleA("libGLESv2.dll"); } static HMODULE E(){ return GetModuleHandleA("libEGL.dll"); }
  static int bound(u32 k){ int v=0; static auto gi=fn<void(*)(u32,int*)>(G(),"glGetIntegerv"); gi(k,&v); return v; }
  void add(Rec r){ std::lock_guard<std::mutex> l(mx); for(auto&q:recs) if(q.rb==r.rb&&q.id==r.id&&q.level==r.level){ q=r; return; } recs.push_back(r); }
  void texture(u32 target,int level,u32 a,int w,int h,u32 b,u32 t){ if(on&&target==0xDE1&&w==scr.W&&h==scr.H) add({false,(u32)bound(0x8069),level,a,b,t}); }
  void buffer(u32 a,int w,int h){ if(on&&w==scr.W&&h==scr.H) add({true,(u32)bound(0x8CA7),0,a,0,0}); }
  void request(int h){ if(on&&h>0) want=h; }
  void install(Lib*g,bool ok){ auto f=[&](const char*n){ auto i=g->exp.find(n); return i==g->exp.end()?u64(0):u64(i->second); }; backBuffer=f("_Z22VCScreen_GetBackBufferj"); sync=f("_Z19VCScreen_RenderSyncv"); on=ok&&backBuffer&&sync;
    if(!on) return; Cloth::before(g,"_Z19VCScreen_BeginFramev",[this](Cpu&c){ if(want) change(c); });
    for(auto n:{"_Z37VCView_SetCameraPositionAimUpAndRightP6VCVIEWPKDv4_fS3_S3_S3_","_Z37VCView_SetHorizontalCameraPerspectiveP6VCVIEWf5_bool"}) Cloth::before(g,n,[this](Cpu&c){ if(D) camera((u8*)c.x(0)); }); }
  // the cameras of a match are made once and keep the size of the picture from then: give them the new one when the game next aims them
  void camera(u8*v){ if(!v) return; float w=*(float*)(v+0x230),h=*(float*)(v+0x234); int now=*(u16*)(D+0x22a60+0xca); u64 t=*(u64*)(v+0x1f0); if(w!=(float)scr.W||h==(float)now||(h!=(float)from&&h!=(float)first)||(t&&t!=(u64)D+0x22a60)||*(u64*)(v+0x220)) return;
    float k=now/h; *(float*)(v+0x204)*=k; *(float*)(v+0x214)*=k; *(float*)(v+0x234)=(float)now; v[0x1dc]=0xff; }
  // the game's main thread, between two frames
  void change(Cpu&c){ if(gl) return; int h=want.exchange(0),old=scr.H; if(h==old) return; u64 keep[31]; for(int i=0;i<31;i++) keep[i]=c.x(i); u64 bb=c.call(backBuffer,{0}); c.call(sync,{}); for(int i=0;i<31;i++) c.x(i,keep[i]); if(!bb) return; D=(u8*)bb-0x22a60; std::string at;
    for(int o=0x22900;o<0x22e00;o+=2){ char b[24]; if(*(u16*)(D+o)==scr.W&&*(u16*)(D+o+2)==old){ *(u16*)(D+o+2)=(u16)h; snprintf(b,24," %x",o); at+=b; } else if(!(o&3)&&*(u32*)(D+o)==(u32)scr.W&&*(u32*)(D+o+4)==(u32)old){ *(u32*)(D+o+4)=h; snprintf(b,24," %x*",o); at+=b; } }
    if(!first) first=old; from=old; scr.H=h; gl=h; note("picture shape: %dx%d -> %dx%d, places%s",scr.W,old,scr.W,h,at.c_str()); PostMessageA(scr.top,WM_APP+2,0,0); }
  // the thread that draws, before its first command of the new frame
  void draw(){ int h=gl; if(!h) return; auto cur=fn<u64(*)()>(E(),"eglGetCurrentContext"); if(!cur||!cur()) return; static std::mutex one; std::lock_guard<std::mutex> l0(one); if(!gl) return;
    auto bt=fn<void(*)(u32,u32)>(G(),"glBindTexture"),br=fn<void(*)(u32,u32)>(G(),"glBindRenderbuffer"); auto ti=fn<void(*)(u32,int,u32,int,int,int,u32,u32,const void*)>(G(),"glTexImage2D"); auto rs=fn<void(*)(u32,u32,int,int)>(G(),"glRenderbufferStorage"); auto er=fn<u32(*)()>(G(),"glGetError"); int t=bound(0x8069),r=bound(0x8CA7); while(er());
    { std::lock_guard<std::mutex> l(mx); for(auto&q:recs){ if(q.rb){ br(0x8D41,q.id); rs(0x8D41,q.a,scr.W,h); } else { bt(0xDE1,q.id); ti(0xDE1,q.level,q.a,scr.W,h,0,q.b,q.c,0); } u32 e=er(); note("  %s %u kind %x: %s",q.rb?"buffer":"picture",q.id,q.a,e?"FAILED":"ok"); } } bt(0xDE1,t); br(0x8D41,r);
    u64 ctx=cur(),was=*(u64*)(D+0x22d40); auto mc=fn<u32(*)(u64,u64,u64,u64)>(E(),"eglMakeCurrent"); auto cs=fn<u64(*)(u64,u64,HWND,const int*)>(E(),"eglCreateWindowSurface"); auto ds=fn<u32(*)(u64,u64)>(E(),"eglDestroySurface"); auto si=fn<u32(*)(u64,int)>(E(),"eglSwapInterval"); auto ge=fn<u32(*)()>(E(),"eglGetError");
    mc(dpy,0,0,0); ds(dpy,was); const int a[]={0x3201,1,0x3057,scr.W,0x3056,h,0x3038}; u64 s=cs(dpy,conf,scr.view,a); u32 e=ge(); *(u64*)(D+0x22d40)=s; u32 k=mc(dpy,s,s,ctx); si(dpy,0); note("  screen picture: %s (%x), in use %u",s?"ok":"FAILED",e,k); gl=0; }
}; inline Reshape reshape;
