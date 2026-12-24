#pragma once
// A menu page runs its animations in a loop over its parts. When one ends, the page's own action is called from inside that loop, and "NEXT" on the team page starts a whole game there: the page is closed
// and its memory goes to the arena's textures. The loop then goes on reading the page's parts, which stopped the game (Freestyle after a match). With this the loop ends if its page was closed meanwhile.
#include "cloth.h"
struct MenuFix{ u64 base=0; struct Mark{ u64 inst,page; }; std::map<u64,Mark> open; std::mutex mx;
  static constexpr u64 LOOP=0xf2cbbc,LIST=0x2ebd028; // where the loop takes the next part; the game's list of pages
  bool frameUp(u64&fp,u64&part,u64&lay){ if(*(u64*)(fp+8)!=base+LOOP) return false; part=fp-0x10; lay=*(u64*)(fp-8); fp=*(u64*)fp; return true; } // a part can hold a page of its own
  // the page (or its wide version) if an open menu holds it: depth at +0x3344, menus from +0x178, each menu's page at +0x68. Some pages are in the game's list as well
  u64 inUse(u64 inst,u64 lay,bool wide){ auto is=[&](u64 l){ if(l==lay) return true; if(wide&&l) for(u64 a=*(u64*)(l+0xa8),k=0;a&&k<4&&readable(a+0xa8);a=*(u64*)(a+0xa8),k++) if(a==lay) return true; return false; };
    for(i32 i=0,d=*(i32*)(inst+0x3344);i<=d&&i<32;i++) if(u64 m=*(u64*)(inst+0x178+i*8ull)) if(u64 l=*(u64*)(m+0x68)) if(is(l)) return l;
    int n=0; for(u64 l=*(u64*)(base+LIST);l&&n<200&&readable(l+0xb0);l=*(u64*)(l+0xb0),n++) if(is(l)) return l; return 0; }
  void install(Lib*g){ base=(u64)g->base; u32*p=(u32*)(base+0xf2cb2c); static const u32 was[12]={0xF900529F,0,0xB9736019,0,0xB940AA88,0xB9336008,0xF9400708,0x29400700,0xD63F0100,0,0xB9336019,0x14000019};
    for(int i=0;i<12;i++) if(was[i]?p[i]!=was[i]:(p[i]>>26)!=0x25){ printf("menu guard: this game file is different (%d: %08x)\n",i,p[i]); return; }
    u32 before=*(u32*)stub("menu action",[this](Cpu&c){ u64 fp=c.x(29),lay=c.x(19),part; Mark m{c.x(0),0}; while(frameUp(fp,part,lay)); m.page=inUse(m.inst,lay,true); std::lock_guard<std::mutex> l(mx); open[c.x(29)]=m; });
    u32 after=*(u32*)stub("menu action done",[this](Cpu&c){ static u64 none=0; Mark m; { std::lock_guard<std::mutex> l(mx); auto i=open.find(c.x(29)); m=i->second; open.erase(i); } *(u32*)(m.inst+0x3360)=(u32)c.x(25);
      if(!m.page||inUse(m.inst,m.page,false)) return; u64 fp=c.x(29),part,lay; c.jit->SetRegister(20,(u64)&none); while(frameUp(fp,part,lay)) *(u64*)part=(u64)&none; if(getenv("MENULOG")) note("Menu: a page was closed by its own action, its loop ends here"); });
    u32 q[12]={p[0],p[1],p[2],p[4],p[5],before,p[6],p[7],p[8],after,0xD503201F,p[11]}; memcpy(p,q,sizeof q); }
}; inline MenuFix menufix;
