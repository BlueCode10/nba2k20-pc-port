// compares the fast maths with the exact maths on the vector operations the game's clothes use. usage: clothtest  (EXACT_MATH=1 for the exact side), prints results
#include "core.h"
#include <cmath>
int main(){ onFault=[](Cpu&,const std::string&m){printf("FAULT %s\n",m.c_str());}; 
 struct{const char*n;u32 k;} t[]={{"fadd",0x4E22D420},{"fsub",0x4EA2D420},{"fmul",0x6E22DC20},{"fmla",0x4E22CC20},{"fmls",0x4EA2CC20},{"fmin",0x4EA2F420},{"fmax",0x4E22F420},{"fsqrt",0x6EA1F820},{"frsqrte",0x6EA1D820},{"faddp",0x6E22D420},{"fdiv",0x6E22FC20},{"frecpe",0x4EA1D820}};
 u32*p=(u32*)VirtualAlloc(0,4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE); for(int i=0;i<12;i++){p[i*2]=t[i].k;p[i*2+1]=0xD65F03C0;} static Cpu c; me=&c; u32 s=12345; auto r=[&]{ s=s*1664525+1013904223; float f=std::ldexp((s>>8)/16777216.f+.5f,(int)(s%17)-8); if(s&64)f=-f; return f; };
 for(int i=0;i<12;i++) for(int q=0;q<20000;q++){ float a[4],b[4],d[4]; for(int j=0;j<4;j++){a[j]=r();b[j]=r();d[j]=r(); if(i==7||i==8)a[j]=fabsf(a[j]);} A::Vector A_,B_,D_; memcpy(&A_,a,16);memcpy(&B_,b,16);memcpy(&D_,d,16); c.jit->SetVector(0,D_);c.jit->SetVector(1,A_);c.jit->SetVector(2,B_); c.run((u64)(p+i*2)); auto o=c.jit->GetVector(0); fwrite(&i,4,1,stdout); fwrite(&o,16,1,stdout); } }
