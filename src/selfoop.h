#pragma once
// X + Y (Square + Triangle) together: self alley-oop. The game has the move, but its buttons only reach it through an alley-oop pass aimed at the hoop with no teammate in the way.
// This calls the game's own set-up for it, which keeps the game's own rules: live ball, no defender close in front, and a dunk that fits the player, distance and angle.
#include "cloth.h"
#include "pad.h"
struct SelfOop{ u64 setup=0,ball=0;
  void install(Lib*g){ auto f=[&](const char*n){ auto i=g->exp.find(n); return i==g->exp.end()?u64(0):u64(i->second); }; setup=f("_Z16MVS_SetupSelfOopP12AI_NBA_ACTOR"); ball=f("_Z26AI_GetNBAActorAttachedBallPK12AI_NBA_ACTOR"); if(!setup||!ball) return;
    Cloth::before(g,"_Z47Con_CommandQueue_AttemptToEnqueueCurrentCommandP8AI_ACTORP14CON_CONTROLLER",[this](Cpu&c){ tick(c,c.x(0),c.x(1)); }); }
  // once a frame for every player on the court; a controller number of -1 means the computer moves him
  void tick(Cpu&c,u64 a,u64 con){ if(!pad||!a||!con||*(int*)con<0||*(u32*)(a+0xd0)!=1) return; u64 mv=*(u64*)(a+0x30),phys=*(u64*)(a+0x40),team=*(u64*)(a+0x98); if(!mv||!phys||!team||!*(u64*)(team+0x50)||!c.call(ball,{a})) return;
    float*p=(float*)(phys+0x30), hoop=*(int*)*(u64*)(team+0x50)*1274.445f, d=std::hypot(p[0],p[2]-hoop); double t=now(); pad->oopNear=d>260&&d<725?t:0; // cm; the game's own set-ups start 3.3 to 6.6 m out, give or take 0.6
    double at=pad->oop.load(); if(!at) return; if(t-at>.35){ pad->oop=0; note("Self alley-oop: not possible here (%.1f m from the hoop)",d/100); return; }
    // the same question the game asks before it starts an alley-oop pass (command 15) from the current move
    u64 st=*(u64*)(mv+8); if(!st) return; u64 in=*(u64*)(st+0x40),out=*(u64*)(st+0x48); if(!in||(int)c.call(in,{a,15})<1||(out&&!(u32)c.call(out,{a,15,0}))) return;
    if((u32)c.call(setup,{a})){ pad->oop=0; *(u32*)(con+0x2c)=0; *(u32*)(con+0x30)=0; note("Self alley-oop: started %.1f m from the hoop",d/100); } }
}; inline SelfOop selfoop;
