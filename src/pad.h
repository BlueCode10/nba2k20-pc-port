// Xbox controllers (XInput) and PlayStation controllers (DualShock 4 / DualSense, USB or Bluetooth, read directly) -> the Android gamepad events the game already understands
#pragma once
#include "libc.h"
#include <xinput.h>
#include <thread>
#include <setupapi.h>
#include <hidsdi.h>
// PlayStation controllers: Windows gives them no XInput, so their own reports are read and turned into an Xbox pad (Cross=A, Circle=B, Square=X, Triangle=Y, L1/R1=LB/RB, L2/R2=triggers, Share/Create=Back, Options=Start)
inline bool psParse(const unsigned char*r,int n,bool sense,XINPUT_GAMEPAD&g){ g={}; int o; if(n<10) return false;
  if(r[0]==0x01) o=1; else if(r[0]==0x11&&!sense) o=3; else if(r[0]==0x31&&sense) o=2; else return false;
  bool full=sense?(r[0]!=0x01||n>=40):true; /* DualSense over Bluetooth before setup sends the DualShock 4 layout */ int st=o, bt, b1, b2, l2, r2;
  if(sense&&full){ if(n<o+10) return false; l2=r[o+4]; r2=r[o+5]; bt=r[o+7]; b1=r[o+8]; b2=r[o+9]; } else { if(n<o+9) return false; bt=r[o+4]; b1=r[o+5]; b2=r[o+6]; l2=r[o+7]; r2=r[o+8]; }
  auto ax=[](int v,bool inv){ int x=inv?128-v:v-128; x=x*258; return (SHORT)std::clamp(x,-32768,32767); };
  g.sThumbLX=ax(r[st],false); g.sThumbLY=ax(r[st+1],true); g.sThumbRX=ax(r[st+2],false); g.sThumbRY=ax(r[st+3],true);
  static const WORD H[8]={XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_UP|XINPUT_GAMEPAD_DPAD_RIGHT,XINPUT_GAMEPAD_DPAD_RIGHT,XINPUT_GAMEPAD_DPAD_RIGHT|XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_DOWN|XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_LEFT|XINPUT_GAMEPAD_DPAD_UP};
  WORD w=(bt&15)<8?H[bt&15]:0; if(bt&0x10) w|=XINPUT_GAMEPAD_X; if(bt&0x20) w|=XINPUT_GAMEPAD_A; if(bt&0x40) w|=XINPUT_GAMEPAD_B; if(bt&0x80) w|=XINPUT_GAMEPAD_Y;
  if(b1&1) w|=XINPUT_GAMEPAD_LEFT_SHOULDER; if(b1&2) w|=XINPUT_GAMEPAD_RIGHT_SHOULDER; if(b1&0x10) w|=XINPUT_GAMEPAD_BACK; if(b1&0x20) w|=XINPUT_GAMEPAD_START; if(b1&0x40) w|=XINPUT_GAMEPAD_LEFT_THUMB; if(b1&0x80) w|=XINPUT_GAMEPAD_RIGHT_THUMB; (void)b2;
  g.wButtons=w; g.bLeftTrigger=(BYTE)l2; g.bRightTrigger=(BYTE)r2; return true; }
struct PsPad{ std::mutex mx; XINPUT_GAMEPAD st{}; std::atomic<bool> on{false}; std::atomic<HANDLE> h{INVALID_HANDLE_VALUE}; bool sense=false;
  static int kind(USHORT v,USHORT p){ if(v!=0x054c) return 0; if(p==0x05c4||p==0x09cc||p==0x0ba0) return 1; if(p==0x0ce6||p==0x0df2) return 2; return 0; }
  HANDLE find(){ GUID hg; HidD_GetHidGuid(&hg); HDEVINFO di=SetupDiGetClassDevsA(&hg,0,0,DIGCF_PRESENT|DIGCF_DEVICEINTERFACE); if(di==INVALID_HANDLE_VALUE) return INVALID_HANDLE_VALUE; HANDLE got=INVALID_HANDLE_VALUE;
    SP_DEVICE_INTERFACE_DATA id{sizeof id}; for(DWORD i=0;got==INVALID_HANDLE_VALUE&&SetupDiEnumDeviceInterfaces(di,0,&hg,i,&id);i++){ DWORD need=0; SetupDiGetDeviceInterfaceDetailA(di,&id,0,0,&need,0); if(!need) continue; std::vector<char> b(need); auto*d=(SP_DEVICE_INTERFACE_DETAIL_DATA_A*)b.data(); d->cbSize=sizeof *d; if(!SetupDiGetDeviceInterfaceDetailA(di,&id,d,need,0,0)) continue;
      HANDLE f=CreateFileA(d->DevicePath,GENERIC_READ|GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,0,0); if(f==INVALID_HANDLE_VALUE) f=CreateFileA(d->DevicePath,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_EXISTING,0,0); if(f==INVALID_HANDLE_VALUE) continue;
      HIDD_ATTRIBUTES a{sizeof a}; int k=HidD_GetAttributes(f,&a)?kind(a.VendorID,a.ProductID):0; if(k){ sense=k==2; got=f; { std::lock_guard<std::mutex> l(logMx); printf("[%6.1f] PlayStation controller connected (%s)\n",now(),sense?"DualSense":"DualShock 4"); } } else CloseHandle(f); }
    SetupDiDestroyDeviceInfoList(di); return got; }
  void start(){ std::thread([this]{ unsigned char r[600]; for(;;){ HANDLE f=find(); if(f==INVALID_HANDLE_VALUE){ Sleep(2000); continue; } h=f; DWORD n;
      while(ReadFile(f,r,sizeof r,&n,0)){ XINPUT_GAMEPAD g; if(psParse(r,(int)n,sense,g)){ std::lock_guard<std::mutex> l(mx); st=g; on=true; } }
      on=false; h=INVALID_HANDLE_VALUE; CloseHandle(f); { std::lock_guard<std::mutex> l(logMx); printf("[%6.1f] PlayStation controller disconnected\n",now()); } Sleep(500); } }).detach(); }
  bool get(XINPUT_GAMEPAD&g){ if(!on) return false; std::lock_guard<std::mutex> l(mx); g=st; return true; }
};
// Keyboard: acts as the same controller. Every key can be changed on the launcher's CONTROLS page (settings.txt key_<id>=<virtual key>)
struct KeyAct{ const char*id,*name,*pad; int def; };
inline const KeyAct KEYACTS[]={
  {"up","Move up","Left stick",'W'},{"down","Move down","Left stick",'S'},{"left","Move left","Left stick",'A'},{"right","Move right","Left stick",'D'},
  {"dup","Dribble up","Right stick",VK_UP},{"ddown","Dribble down","Right stick",VK_DOWN},{"dleft","Dribble left","Right stick",VK_LEFT},{"dright","Dribble right","Right stick",VK_RIGHT},
  {"shoot","Shoot","X",VK_OEM_2},{"pass","Pass","A",VK_OEM_PERIOD},
  {"post","Post up","Y",VK_OEM_COMMA},{"sprint","Sprint","RT",VK_SHIFT},{"defense","Tight defense","LT",VK_CONTROL},{"assist","Defensive assist","LB",'Q'},{"takeover","Takeover","R3",'E'},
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
    static const std::pair<int,WORD> B[]={{K_SHOOT,XINPUT_GAMEPAD_X},{K_PASS,XINPUT_GAMEPAD_A},{K_POST,XINPUT_GAMEPAD_Y},{K_B,XINPUT_GAMEPAD_B},{K_ASSIST,XINPUT_GAMEPAD_LEFT_SHOULDER},{K_RB,XINPUT_GAMEPAD_RIGHT_SHOULDER},{K_L3,XINPUT_GAMEPAD_LEFT_THUMB},{K_TAKEOVER,XINPUT_GAMEPAD_RIGHT_THUMB},{K_PAUSE,XINPUT_GAMEPAD_START},{K_BACK,XINPUT_GAMEPAD_BACK}};
    for(auto[a,b]:B) if(K(a)) g.wButtons|=b;
    // 1-4 stay the D-pad unless one of them was given to an action
    static const std::pair<int,WORD> D[]={{'1',XINPUT_GAMEPAD_DPAD_UP},{'2',XINPUT_GAMEPAD_DPAD_RIGHT},{'3',XINPUT_GAMEPAD_DPAD_DOWN},{'4',XINPUT_GAMEPAD_DPAD_LEFT}}; for(auto[v,b]:D) if(k(v)&&!mapped(v)) g.wButtons|=b;
    /* post up is Y, held as long as the key is held, the same as on a controller */
    auto st=[&](int l,int r,int u,int d,SHORT&X,SHORT&Y){ int x=K(r)-K(l), y=K(u)-K(d); if(x||y){ int m=x&&y?23170:32767; X=SHORT(x*m); Y=SHORT(y*m); } }; st(K_LEFT,K_RIGHT,K_UP,K_DOWN,g.sThumbLX,g.sThumbLY); st(K_DLEFT,K_DRIGHT,K_DUP,K_DDOWN,g.sThumbRX,g.sThumbRY); if(K(K_SPRINT)) g.bRightTrigger=255; if(K(K_DEF)) g.bLeftTrigger=255; memset(tap,0,256); }
};
struct Pad{ std::atomic<double> r3{0}; /* when R3 was last pressed */ Keys keys;  XINPUT_GAMEPAD last{}; int slot=-1; double nextLook=0,sent=0,active=0; bool test=getenv("TEST_PAD")!=nullptr; XINPUT_GAMEPAD fake{};
  static float stick(int v,int dead){ float a=std::abs((float)v); if(a<=dead) return 0; a=std::min(1.f,(a-dead)/(32767.f-dead)); return v<0?-a:a; }
  static float trig(int v){ return v<30?0.f:(v-30)/225.f; }
  void key(int code,bool down){ Ev e{1,down?0:1,0,0,code}; e.src=0x501; pushEv(e); }
  /* X + Y together (Square + Triangle) = self alley-oop, see selfoop.h. Only with the ball and close enough to the hoop is a press of X or Y held back for 50 ms to see if the other one follows;
     releases are never held back, and everywhere else (threes, defense, menus) both buttons go straight through. */
  std::atomic<double> oop{0},oopNear{0}; double xyAt[2]{}; WORD xySent=0; bool oopHold=false;
  void combo(XINPUT_GAMEPAD&g){ const WORD XY=XINPUT_GAMEPAD_X|XINPUT_GAMEPAD_Y; WORD raw=g.wButtons&XY; double t=now(); bool near_=t-oopNear.load()<.25; if(!raw) oopHold=false; if(oopHold){ g.wButtons&=~XY; xySent=0; xyAt[0]=xyAt[1]=0; return; }
    WORD out=0; for(int i=0;i<2;i++){ WORD b=i?XINPUT_GAMEPAD_Y:XINPUT_GAMEPAD_X; if(raw&b){ if(!xyAt[i]) xyAt[i]=t; if((xySent&b)||!near_||t-xyAt[i]>=.05) out|=b; } else { if(xyAt[i]&&!(xySent&b)) out|=b; /* a quick tap */ xyAt[i]=0; } }
    if(raw==XY&&near_&&!xySent){ oop=t; oopHold=true; g.wButtons&=~XY; return; }
    xySent=out; g.wButtons=(g.wButtons&~XY)|out; }
  void apply(const XINPUT_GAMEPAD&g){ static const std::pair<WORD,int> K[]={{XINPUT_GAMEPAD_A,96},{XINPUT_GAMEPAD_B,97},{XINPUT_GAMEPAD_X,99},{XINPUT_GAMEPAD_Y,100},{XINPUT_GAMEPAD_LEFT_SHOULDER,102},{XINPUT_GAMEPAD_RIGHT_SHOULDER,103},{XINPUT_GAMEPAD_LEFT_THUMB,106},{XINPUT_GAMEPAD_RIGHT_THUMB,107},{XINPUT_GAMEPAD_START,108},{XINPUT_GAMEPAD_BACK,109}};
    for(auto[b,k]:K) if((g.wButtons^last.wButtons)&b) key(k,g.wButtons&b);
    double t=now(); if(g.wButtons&~last.wButtons&XINPUT_GAMEPAD_RIGHT_THUMB) r3=t; bool moved=g.sThumbLX!=last.sThumbLX||g.sThumbLY!=last.sThumbLY||g.sThumbRX!=last.sThumbRX||g.sThumbRY!=last.sThumbRY||g.bLeftTrigger!=last.bLeftTrigger||g.bRightTrigger!=last.bRightTrigger||((g.wButtons^last.wButtons)&15); if(moved) active=t;
    // at most 60 updates a second; repeat for a moment after the last change so a dropped release cannot stick
    if((moved||pending||(t-active<2&&t-sent>.25))&&t-sent>=1/60.){ Ev e{2,2,0,0,0}; e.src=0x1000010; e.ax[0]=stick(g.sThumbLX,7849); e.ax[1]=-stick(g.sThumbLY,7849); e.ax[2]=stick(g.sThumbRX,8689); e.ax[3]=-stick(g.sThumbRY,8689); e.ax[4]=trig(g.bLeftTrigger); e.ax[5]=trig(g.bRightTrigger); WORD b=g.wButtons; e.ax[6]=(b&XINPUT_GAMEPAD_DPAD_RIGHT?1.f:0.f)-(b&XINPUT_GAMEPAD_DPAD_LEFT?1.f:0.f); e.ax[7]=(b&XINPUT_GAMEPAD_DPAD_DOWN?1.f:0.f)-(b&XINPUT_GAMEPAD_DPAD_UP?1.f:0.f); pushEv(e); sent=t; pending=false; } else if(moved) pending=true;
    last=g; }
  bool pending=false;
  PsPad ps; bool psStarted=false;
  /* an Xbox pad and a PlayStation pad can both be used: buttons add up, the stick pushed further wins */
  static void mix(XINPUT_GAMEPAD&g,const XINPUT_GAMEPAD&p){ g.wButtons|=p.wButtons; g.bLeftTrigger=std::max(g.bLeftTrigger,p.bLeftTrigger); g.bRightTrigger=std::max(g.bRightTrigger,p.bRightTrigger); auto m=[](SHORT&a,SHORT b){ if(std::abs((int)b)>std::abs((int)a)) a=b; }; m(g.sThumbLX,p.sThumbLX); m(g.sThumbLY,p.sThumbLY); m(g.sThumbRX,p.sThumbRX); m(g.sThumbRY,p.sThumbRY); }
  bool read(bool focused,XINPUT_GAMEPAD&g){ if(!psStarted){ psStarted=true; if(!getenv("NO_PS_PAD")) ps.start(); } bool x=readX(focused,g); XINPUT_GAMEPAD p; if(ps.get(p)){ if(focused) mix(g,p); return true; } return x; }
  bool readX(bool focused,XINPUT_GAMEPAD&g){ g={}; double t=now(); XINPUT_STATE s{}; if(slot<0){ if(t<nextLook) return false; nextLook=t+2; for(int i=0;i<4;i++) if(!XInputGetState(i,&s)){ slot=i; std::lock_guard<std::mutex> l(logMx); printf("[%6.1f] controller connected (slot %d)\n",t,i+1); break; } if(slot<0) return false; }
    if(XInputGetState(slot,&s)){ { std::lock_guard<std::mutex> l(logMx); printf("[%6.1f] controller disconnected\n",t); } slot=-1; return true; } if(focused) g=s.Gamepad; return true; }
  void poll(bool focused){ XINPUT_GAMEPAD g{}; bool have=test?(g=fake,true):read(focused,g); if(keys.used&&!test){ keys.merge(g); have=true; } { static bool lg=getenv("PAD_LOG")!=nullptr; static WORD lb=0; if(lg&&g.wButtons!=lb){ printf("[%6.2f] pad buttons %04x\n",now(),g.wButtons); lb=g.wButtons; } } if(have){ combo(g); apply(g); } }
}; inline Pad* pad;
