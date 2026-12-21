// Xbox controllers (XInput) -> the Android gamepad events the game already understands
#pragma once
#include "libc.h"
#include <xinput.h>
// Keyboard: acts as the same controller. WASD left stick, arrows right stick, J K L I placed like X A B Y
struct Keys{ bool down[256]{},tap[256]{},used=false; void set(int vk,bool d){ if(vk<0||vk>255) return; if(d){ used=true; tap[vk]=true; } down[vk]=d; } void clear(){ memset(down,0,256); memset(tap,0,256); }
  void merge(XINPUT_GAMEPAD&g){ auto k=[&](int v){ return down[v]||tap[v]; }; static const std::pair<int,WORD> B[]={{'K',XINPUT_GAMEPAD_A},{'L',XINPUT_GAMEPAD_B},{'J',XINPUT_GAMEPAD_X},{VK_SPACE,XINPUT_GAMEPAD_X},{'I',XINPUT_GAMEPAD_Y},{'Q',XINPUT_GAMEPAD_LEFT_SHOULDER},{'E',XINPUT_GAMEPAD_RIGHT_SHOULDER},{'C',XINPUT_GAMEPAD_LEFT_THUMB},{'V',XINPUT_GAMEPAD_RIGHT_THUMB},{VK_RETURN,XINPUT_GAMEPAD_START},{VK_TAB,XINPUT_GAMEPAD_BACK},{'1',XINPUT_GAMEPAD_DPAD_UP},{'2',XINPUT_GAMEPAD_DPAD_RIGHT},{'3',XINPUT_GAMEPAD_DPAD_DOWN},{'4',XINPUT_GAMEPAD_DPAD_LEFT}}; for(auto[v,b]:B) if(k(v)) g.wButtons|=b;
    auto st=[&](int l,int r,int u,int d,SHORT&X,SHORT&Y){ int x=k(r)-k(l), y=k(u)-k(d); if(x||y){ int m=x&&y?23170:32767; X=SHORT(x*m); Y=SHORT(y*m); } }; st('A','D','W','S',g.sThumbLX,g.sThumbLY); st(VK_LEFT,VK_RIGHT,VK_UP,VK_DOWN,g.sThumbRX,g.sThumbRY); if(k(VK_SHIFT)) g.bRightTrigger=255; if(k(VK_CONTROL)) g.bLeftTrigger=255; memset(tap,0,256); }
};
struct Pad{ std::atomic<double> r3{0}; /* when R3 was last pressed */ Keys keys;  XINPUT_GAMEPAD last{}; int slot=-1; double nextLook=0,sent=0,active=0; bool test=getenv("TEST_PAD")!=nullptr; XINPUT_GAMEPAD fake{};
  static float stick(int v,int dead){ float a=std::abs((float)v); if(a<=dead) return 0; a=std::min(1.f,(a-dead)/(32767.f-dead)); return v<0?-a:a; }
  static float trig(int v){ return v<30?0.f:(v-30)/225.f; }
  void key(int code,bool down){ Ev e{1,down?0:1,0,0,code}; e.src=0x501; pushEv(e); }
  void apply(const XINPUT_GAMEPAD&g){ static const std::pair<WORD,int> K[]={{XINPUT_GAMEPAD_A,96},{XINPUT_GAMEPAD_B,97},{XINPUT_GAMEPAD_X,99},{XINPUT_GAMEPAD_Y,100},{XINPUT_GAMEPAD_LEFT_SHOULDER,102},{XINPUT_GAMEPAD_RIGHT_SHOULDER,103},{XINPUT_GAMEPAD_LEFT_THUMB,106},{XINPUT_GAMEPAD_RIGHT_THUMB,107},{XINPUT_GAMEPAD_START,108},{XINPUT_GAMEPAD_BACK,109}};
    for(auto[b,k]:K) if((g.wButtons^last.wButtons)&b) key(k,g.wButtons&b);
    double t=now(); if(g.wButtons&~last.wButtons&XINPUT_GAMEPAD_RIGHT_THUMB) r3=t; bool moved=g.sThumbLX!=last.sThumbLX||g.sThumbLY!=last.sThumbLY||g.sThumbRX!=last.sThumbRX||g.sThumbRY!=last.sThumbRY||g.bLeftTrigger!=last.bLeftTrigger||g.bRightTrigger!=last.bRightTrigger||((g.wButtons^last.wButtons)&15); if(moved) active=t;
    // at most 60 updates a second; repeat for a moment after the last change so a dropped release cannot stick
    if((moved||pending||(t-active<2&&t-sent>.25))&&t-sent>=1/60.){ Ev e{2,2,0,0,0}; e.src=0x1000010; e.ax[0]=stick(g.sThumbLX,7849); e.ax[1]=-stick(g.sThumbLY,7849); e.ax[2]=stick(g.sThumbRX,8689); e.ax[3]=-stick(g.sThumbRY,8689); e.ax[4]=trig(g.bLeftTrigger); e.ax[5]=trig(g.bRightTrigger); WORD b=g.wButtons; e.ax[6]=(b&XINPUT_GAMEPAD_DPAD_RIGHT?1.f:0.f)-(b&XINPUT_GAMEPAD_DPAD_LEFT?1.f:0.f); e.ax[7]=(b&XINPUT_GAMEPAD_DPAD_DOWN?1.f:0.f)-(b&XINPUT_GAMEPAD_DPAD_UP?1.f:0.f); pushEv(e); sent=t; pending=false; } else if(moved) pending=true;
    last=g; }
  bool pending=false;
  bool read(bool focused,XINPUT_GAMEPAD&g){ g={}; double t=now(); XINPUT_STATE s{}; if(slot<0){ if(t<nextLook) return false; nextLook=t+2; for(int i=0;i<4;i++) if(!XInputGetState(i,&s)){ slot=i; std::lock_guard<std::mutex> l(logMx); printf("[%6.1f] controller connected (slot %d)\n",t,i+1); break; } if(slot<0) return false; }
    if(XInputGetState(slot,&s)){ { std::lock_guard<std::mutex> l(logMx); printf("[%6.1f] controller disconnected\n",t); } slot=-1; return true; } if(focused) g=s.Gamepad; return true; }
  void poll(bool focused){ XINPUT_GAMEPAD g{}; bool have=test?(g=fake,true):read(focused,g); if(keys.used){ keys.merge(g); have=true; } if(have) apply(g); }
}; inline Pad* pad;
