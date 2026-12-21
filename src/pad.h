// Xbox controllers (XInput) -> the Android gamepad events the game already understands
#pragma once
#include "libc.h"
#include <xinput.h>
// Keyboard: acts as the same controller. Every key can be changed on the launcher's CONTROLS page (settings.txt key_<id>=<virtual key>)
struct KeyAct{ const char*id,*name,*pad; int def; };
inline const KeyAct KEYACTS[]={
  {"up","Move up","Left stick",'W'},{"down","Move down","Left stick",'S'},{"left","Move left","Left stick",'A'},{"right","Move right","Left stick",'D'},
  {"dup","Dribble up","Right stick",VK_UP},{"ddown","Dribble down","Right stick",VK_DOWN},{"dleft","Dribble left","Right stick",VK_LEFT},{"dright","Dribble right","Right stick",VK_RIGHT},
  {"shoot","Shoot","X",VK_OEM_2},{"pass","Pass","A",VK_OEM_PERIOD},
  {"post","Post up","Y twice",VK_OEM_COMMA},{"sprint","Sprint","RT",VK_SHIFT},{"defense","Tight defense","LT",VK_CONTROL},{"assist","Defensive assist","LB",'Q'},{"takeover","Takeover","R3",'E'},
  {"pause","Pause","Start",VK_RETURN},{"b","B button","B",'L'},{"rb","RB button","RB",0},{"l3","L3 button","L3",'C'},{"back","Back button","Back",VK_TAB}};
enum{ K_UP,K_DOWN,K_LEFT,K_RIGHT,K_DUP,K_DDOWN,K_DLEFT,K_DRIGHT,K_SHOOT,K_PASS,K_POST,K_SPRINT,K_DEF,K_ASSIST,K_TAKEOVER,K_PAUSE,K_B,K_RB,K_L3,K_BACK,NKEYS };
// keys that keep their own job and cannot be given to an action
inline bool keyFixed(int vk){ return vk==VK_ESCAPE||vk==VK_F1||vk==VK_F11||vk==VK_LWIN||vk==VK_RWIN||vk==VK_MENU; }
inline std::string keyName(int vk){ if(!vk) return "None"; if((vk>='A'&&vk<='Z')||(vk>='0'&&vk<='9')) return std::string(1,(char)vk);
  static const std::pair<int,const char*> N[]={{VK_OEM_2,"/"},{VK_OEM_PERIOD,"."},{VK_OEM_COMMA,","},{VK_OEM_1,";"},{VK_OEM_7,"'"},{VK_OEM_4,"["},{VK_OEM_6,"]"},{VK_OEM_5,"\\"},{VK_OEM_MINUS,"-"},{VK_OEM_PLUS,"="},{VK_OEM_3,"`"},{VK_SPACE,"Space"},{VK_SHIFT,"Shift"},{VK_CONTROL,"Ctrl"},{VK_RETURN,"Enter"},{VK_TAB,"Tab"},{VK_BACK,"Backspace"},{VK_CAPITAL,"Caps Lock"},{VK_UP,"Up"},{VK_DOWN,"Down"},{VK_LEFT,"Left"},{VK_RIGHT,"Right"},{VK_INSERT,"Insert"},{VK_DELETE,"Delete"},{VK_HOME,"Home"},{VK_END,"End"},{VK_PRIOR,"Page Up"},{VK_NEXT,"Page Down"}};
  for(auto[v,n]:N) if(v==vk) return n; if(vk>=VK_F1&&vk<=VK_F24) return "F"+std::to_string(vk-VK_F1+1); if(vk>=VK_NUMPAD0&&vk<=VK_NUMPAD9) return "Num "+std::to_string(vk-VK_NUMPAD0);
  char b[64]; UINT sc=MapVirtualKeyA(vk,MAPVK_VK_TO_VSC); if(sc&&GetKeyNameTextA((LONG)sc<<16,b,64)>0) return b; return "Key "+std::to_string(vk); }
struct Keys{ bool down[256]{},tap[256]{},used=false; double postAt=-9; int map[NKEYS]; Keys(){ for(int i=0;i<NKEYS;i++) map[i]=KEYACTS[i].def; }
  void set(int vk,bool d){ if(vk<0||vk>255) return; if(d){ used=true; tap[vk]=true; } down[vk]=d; } void clear(){ memset(down,0,256); memset(tap,0,256); }
  bool mapped(int vk){ for(int i=0;i<NKEYS;i++) if(map[i]==vk) return true; return false; }
  void merge(XINPUT_GAMEPAD&g){ auto k=[&](int v){ return v>0&&v<256&&(down[v]||tap[v]); }; auto K=[&](int a){ return k(map[a]); };
    static const std::pair<int,WORD> B[]={{K_SHOOT,XINPUT_GAMEPAD_X},{K_PASS,XINPUT_GAMEPAD_A},{K_B,XINPUT_GAMEPAD_B},{K_ASSIST,XINPUT_GAMEPAD_LEFT_SHOULDER},{K_RB,XINPUT_GAMEPAD_RIGHT_SHOULDER},{K_L3,XINPUT_GAMEPAD_LEFT_THUMB},{K_TAKEOVER,XINPUT_GAMEPAD_RIGHT_THUMB},{K_PAUSE,XINPUT_GAMEPAD_START},{K_BACK,XINPUT_GAMEPAD_BACK}};
    for(auto[a,b]:B) if(K(a)) g.wButtons|=b;
    // 1-4 stay the D-pad unless one of them was given to an action
    static const std::pair<int,WORD> D[]={{'1',XINPUT_GAMEPAD_DPAD_UP},{'2',XINPUT_GAMEPAD_DPAD_RIGHT},{'3',XINPUT_GAMEPAD_DPAD_DOWN},{'4',XINPUT_GAMEPAD_DPAD_LEFT}}; for(auto[v,b]:D) if(k(v)&&!mapped(v)) g.wButtons|=b;
    /* post up: the game wants Y tapped twice, so one press sends two quick Y taps */ { int v=map[K_POST]; if(v>0&&v<256&&tap[v]) postAt=now(); double t=now()-postAt; if(t<.06||(t>=.13&&t<.19)) g.wButtons|=XINPUT_GAMEPAD_Y; }
    auto st=[&](int l,int r,int u,int d,SHORT&X,SHORT&Y){ int x=K(r)-K(l), y=K(u)-K(d); if(x||y){ int m=x&&y?23170:32767; X=SHORT(x*m); Y=SHORT(y*m); } }; st(K_LEFT,K_RIGHT,K_UP,K_DOWN,g.sThumbLX,g.sThumbLY); st(K_DLEFT,K_DRIGHT,K_DUP,K_DDOWN,g.sThumbRX,g.sThumbRY); if(K(K_SPRINT)) g.bRightTrigger=255; if(K(K_DEF)) g.bLeftTrigger=255; memset(tap,0,256); }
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
  void poll(bool focused){ XINPUT_GAMEPAD g{}; bool have=test?(g=fake,true):read(focused,g); if(keys.used){ keys.merge(g); have=true; } { static bool lg=getenv("PAD_LOG")!=nullptr; static WORD lb=0; if(lg&&g.wButtons!=lb){ printf("[%6.2f] pad buttons %04x\n",now(),g.wButtons); lb=g.wButtons; } } if(have) apply(g); }
}; inline Pad* pad;
