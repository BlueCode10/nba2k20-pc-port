#pragma once
// Pressing a button during the wipe that ends an instant replay stopped the replay but left its screen open, so the picture stayed black for good. The game has already chosen to go back at that point,
// so the press is now ignored there, with the same answer the game itself gives while a replay is starting.
#include "cloth.h"
struct ReplayFix{ void install(Lib*g){ u32*p=(u32*)((u8*)g->base+0xe2d694); /* in the replay's clean-up: "already ending" */ if(p[0]!=0x340000A1||p[12]!=0x2A1F03E0||p[5]!=0x320003E0){ printf("replay guard: this game file is different\n"); return; } p[0]=0x34000181; } }; inline ReplayFix replayfix;
