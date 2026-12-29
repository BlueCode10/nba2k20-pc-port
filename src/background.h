// tests only (BACKGROUND=1): every window of the game opens behind the other windows and never takes the keyboard
#pragma once
#include <windows.h>
#include <cstdlib>
inline LRESULT CALLBACK bgActivate(int c,WPARAM w,LPARAM l){ return c==HCBT_ACTIVATE||c==HCBT_SETFOCUS?1:CallNextHookEx(0,c,w,l); }
inline LRESULT CALLBACK bgOrder(int c,WPARAM w,LPARAM l){ auto m=(CWPSTRUCT*)l; if(c==HC_ACTION&&m->message==WM_WINDOWPOSCHANGING&&!(GetWindowLongA(m->hwnd,GWL_STYLE)&WS_CHILD)){ auto p=(WINDOWPOS*)m->lParam; HWND o=GetWindow(m->hwnd,GW_OWNER); if(o) p->flags|=SWP_NOACTIVATE|(p->flags&SWP_SHOWWINDOW?0:SWP_NOZORDER); else p->flags=(p->flags|SWP_NOACTIVATE)&~SWP_NOZORDER; p->hwndInsertAfter=HWND_BOTTOM; } return CallNextHookEx(0,c,w,l); }
inline bool background(){ static const bool on=getenv("BACKGROUND")!=nullptr; return on; }
inline void stayBehind(){ if(!background()) return; SetWindowsHookExA(WH_CBT,bgActivate,0,GetCurrentThreadId()); SetWindowsHookExA(WH_CALLWNDPROC,bgOrder,0,GetCurrentThreadId()); }
