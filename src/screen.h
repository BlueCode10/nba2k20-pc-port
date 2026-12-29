// Picture size, window size and fullscreen. The game draws at W x H; Windows scales that to the window.
#pragma once
#include "files.h"
#include <dwmapi.h>
struct Screen{ int cap=0; /* most frames per second, 0 = no cap */ int W=1280,H=720,setH=720; /* setH: the height of the chosen resolution; H is what the game draws */ bool full=false; HWND top=0,view=0; WINDOWPLACEMENT place{sizeof(WINDOWPLACEMENT)};
  static constexpr int CAPS[4]={0,30,60,90}; void pickCap(int c){ for(int k:CAPS) if(k==c) cap=c; }
  static constexpr int N=6; static constexpr int S[N][2]={{960,540},{1280,720},{1600,900},{1920,1080},{2560,1440},{3840,2160}};
  static constexpr DWORD ST=WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN;
  void pick(int w,int h){ for(auto&s:S) if(s[0]==w&&s[1]==h){W=w;H=setH=h;} }
  void fromCfg(){ int a,c; if(sscanf(cfg.get("resolution").c_str(),"%dx%d",&a,&c)==2) pick(a,c); full=cfg.get("fullscreen")=="1"; cap=0; pickCap(atoi(cfg.get("fpscap").c_str())); }
  void load(const std::string&p){ cfg.load(p); fromCfg(); int a,c; if(const char*e=getenv("RES")) if(sscanf(e,"%dx%d",&a,&c)==2) pick(a,c); if(const char*e=getenv("FULL")) full=atoi(e)!=0; if(const char*e=getenv("FPSCAP")) pickCap(atoi(e)); }
  void save(int w,int h){ cfg.v["resolution"]=std::to_string(w)+"x"+std::to_string(h); cfg.v["fullscreen"]=full?"1":"0"; cfg.v["fpscap"]=std::to_string(cap); cfg.save(); }
  // called right before a picture is shown: waits until it is due
  void pace(){ static double due=0; if(!cap) return; double p=1.0/cap,t=now(); due+=p; if(due<t-p||due>t+p*2){ due=t; return; } if(due-t>.0015) nap(due-t-.001); while(now()<due) _mm_pause(); }
  void layout(){ RECT r; GetClientRect(top,&r); int w=r.right,h=r.bottom; if(w<=0||h<=0||!view) return; int a=w,b=(int)((i64)w*H/W); if(b>h){b=h;a=(int)((i64)h*W/H);} if(!full&&a*100>=w*85&&b*100>=h*85){ a=w; b=h; } /* a maximized window is a little wider than the picture (title bar, taskbar): filled, no black sides */ MoveWindow(view,(w-a)/2,(h-b)/2,a,b,TRUE); }
  // Window mode: the game draws in the shape of the maximized window, so nothing is stretched and there are no black sides. The game takes its
  // shape once, when it starts; after a switch with F11 the other shape comes with the next start.
  int shapeH(){ RECT r; if(full||!GetClientRect(top,&r)||r.right<=0||r.bottom<=0) return setH; int h=(int)((i64)W*r.bottom/r.right)&~1; return h*100<setH*85||h*100>setH*118?setH:h; }
  void shape(){ int h=shapeH(); if(h==setH) return; H=h;
    WINDOWPLACEMENT p{sizeof p}; if(!GetWindowPlacement(top,&p)) return; RECT e{0,0,0,0},&n=p.rcNormalPosition; AdjustWindowRect(&e,ST,FALSE); n.bottom=n.top+e.bottom-e.top+(int)((i64)(n.right-n.left-(e.right-e.left))*H/W); SetWindowPlacement(top,&p); }
  // pulling an edge or corner of the window keeps the picture's shape
  void sizing(WPARAM edge,RECT&r){ RECT e{0,0,0,0}; AdjustWindowRect(&e,ST,FALSE); int bw=e.right-e.left,bh=e.bottom-e.top,w=std::max<int>(r.right-r.left-bw,320),h=std::max<int>(r.bottom-r.top-bh,180);
    if(edge==WMSZ_TOP||edge==WMSZ_BOTTOM) w=(int)((i64)h*W/H); else h=(int)((i64)w*H/W); bool left=edge==WMSZ_LEFT||edge==WMSZ_TOPLEFT||edge==WMSZ_BOTTOMLEFT,up=edge==WMSZ_TOP||edge==WMSZ_TOPLEFT||edge==WMSZ_TOPRIGHT;
    if(left) r.left=r.right-w-bw; else r.right=r.left+w+bw; if(up) r.top=r.bottom-h-bh; else r.bottom=r.top+h+bh; }
  // mouse position in the window -> position in the game's picture
  void map(float&x,float&y){ RECT r; GetClientRect(view,&r); POINT p{0,0}; MapWindowPoints(view,top,&p,1); if(r.right>0&&r.bottom>0){ x=std::clamp((x-p.x)*W/r.right,0.f,W-1.f); y=std::clamp((y-p.y)*H/r.bottom,0.f,H-1.f); } }
  void fullscreen(bool on){ full=on; if(on){ GetWindowPlacement(top,&place); place.showCmd=SW_SHOWMAXIMIZED; /* window mode always comes up maximized */ MONITORINFO m{sizeof m}; GetMonitorInfoA(MonitorFromWindow(top,MONITOR_DEFAULTTONEAREST),&m); SetWindowLongA(top,GWL_STYLE,WS_POPUP|WS_VISIBLE|WS_CLIPCHILDREN); SetWindowPos(top,HWND_TOP,m.rcMonitor.left,m.rcMonitor.top,m.rcMonitor.right-m.rcMonitor.left,m.rcMonitor.bottom-m.rcMonitor.top,SWP_FRAMECHANGED); }
    else { SetWindowLongA(top,GWL_STYLE,ST|WS_VISIBLE); SetWindowPlacement(top,&place); SetWindowPos(top,0,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED); }
    layout(); }
  void (*changed)(int h)=nullptr; void toggle(){ fullscreen(!full); save(W,setH); if(changed) changed(shapeH()); }
  static LRESULT CALLBACK viewProc(HWND h,UINT m,WPARAM w,LPARAM l){ if(m==WM_NCHITTEST) return HTTRANSPARENT; if(m==WM_ERASEBKGND){ /* black until the game draws, never the stale picture behind it */ RECT r; GetClientRect(h,&r); FillRect((HDC)w,&r,(HBRUSH)GetStockObject(BLACK_BRUSH)); return 1; } return DefWindowProcA(h,m,w,l); }
  HWND create(WNDPROC wp){ HINSTANCE in=GetModuleHandleA(0); WNDCLASSA k{}; k.lpfnWndProc=wp; k.hInstance=in; k.lpszClassName="nba2k20port"; k.hIcon=LoadIconA(in,MAKEINTRESOURCEA(1)); k.hCursor=LoadCursor(0,IDC_ARROW); k.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassA(&k); k.lpfnWndProc=viewProc; k.lpszClassName="nba2k20view"; k.hbrBackground=0; RegisterClassA(&k);
    // the window starts at the picture size, or the largest size of that shape that fits the desktop
    RECT wa; SystemParametersInfoA(SPI_GETWORKAREA,0,&wa,0); RECT e{0,0,0,0}; AdjustWindowRect(&e,ST,FALSE); int bw=e.right-e.left,bh=e.bottom-e.top,mw=wa.right-wa.left-bw,mh=wa.bottom-wa.top-bh,w=W,h=H; if(w>mw){w=mw;h=w*H/W;} if(h>mh){h=mh;w=h*W/H;}
    top=CreateWindowA("nba2k20port","NBA 2K20",ST,wa.left+(wa.right-wa.left-w-bw)/2,wa.top+(wa.bottom-wa.top-h-bh)/2,w+bw,h+bh,0,0,in,0); BOOL dark=TRUE; DwmSetWindowAttribute(top,20,&dark,sizeof dark); /* dark title bar */
    // shown only after it has its final shape, so fullscreen never flashes the white window frame first. The picture area is made after
    // that, at its final size: the game's drawing surface takes the size it has when it is made, and a smaller one showed as a white box.
    // It is also kept hidden until the first finished picture (eglSwapBuffers).
    if(full) fullscreen(true); else { ShowWindow(top,SW_SHOWMAXIMIZED); shape(); } RECT cr; GetClientRect(top,&cr); view=CreateWindowA("nba2k20view","",WS_CHILD,0,0,cr.right,cr.bottom,top,0,in,0); layout(); RedrawWindow(top,0,0,RDW_INVALIDATE|RDW_ERASE|RDW_UPDATENOW|RDW_FRAME); /* painted black now: the game loads before its message loop runs, and Windows shows a window that was never painted as white */ return top; }
}; inline Screen scr;
