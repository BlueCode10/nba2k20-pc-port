// Runs the game's own cloth loops (from your game files) and the PC versions on the same data. usage: clothfasttest <libnba2k20_clean_opt.so>
#include "clothfast.h"
#include <cmath>
int main(int n,char**v){ setvbuf(stdout,0,_IONBF,0); onFault=[](Cpu&,const std::string&m){printf("FAULT %s\n",m.c_str()); exit(2);}; FILE*f=fopen(v[1],"rb"); if(!f) return 1; static Cpu c; me=&c; u32*code=(u32*)VirtualAlloc(0,1<<16,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
  // file offset of an address, from the program headers
  u8 h[4096]; fread(h,1,4096,f); u64 ph=*(u64*)(h+32); int pn=*(u16*)(h+56); std::vector<u8> pt(pn*56); _fseeki64(f,ph,SEEK_SET); fread(pt.data(),1,pt.size(),f); auto off=[&](u64 a)->u64{ for(int i=0;i<pn;i++){ u8*p=pt.data()+i*56; u64 o=*(u64*)(p+8),va=*(u64*)(p+16),sz=*(u64*)(p+32); if(*(u32*)p==1&&a>=va&&a<va+sz) return a-va+o; } return 0; };
  u32 seed=7; auto rnd=[&]{ seed=seed*1664525+1013904223; return seed>>8; }; auto fl=[&](float a,float b){ return a+(b-a)*(rnd()&0xffff)/65535.f; }; LARGE_INTEGER q; QueryPerformanceFrequency(&q); auto tick=[]{ LARGE_INTEGER t; QueryPerformanceCounter(&t); return t.QuadPart; }; int bad=0;
  for(int k=0;k<4;k++){ auto&s=clothfast::spots[k]; u32*p=code+k*1024; _fseeki64(f,off(s.at),SEEK_SET); int ni=(s.end-s.at)/4; fread(p,4,ni,f); p[ni]=0xD65F03C0; if(p[0]!=s.first){ printf("%s: other game version\n",s.name); return 1; }
    const int N=1024,G=60; alignas(16) static float P0[N*4],P1[N*4],P2[N*4]; static u32 D[G*16+64]; double worst=0,sum=0; i64 told=0,tnew=0; long cnt=0; int nans=0;
    for(int round=0;round<400;round++){ for(int i=0;i<N;i++){ P0[i*4]=fl(-30,30); P0[i*4+1]=fl(0,80); P0[i*4+2]=fl(-30,30); P0[i*4+3]=1; } // points of a shirt, in the game's units
      alignas(16) float caps[8*4]; auto idx=[&](u32 lim){ return rnd()%lim; };
      if(k<3){ for(int g=0;g<G;g++){ u32*w=D+g*12; for(int i=0;i<8;i++) w[i]=(rnd()&1023)|idx(700)<<10|(1+idx(300))<<22; for(int i=0;i<4;i++) w[8+i]=rnd()<<8^rnd(); } }
      else { for(int i=0;i<8;i++){ caps[i*4]=fl(4,14); caps[i*4+1]=fl(4,14); u32 w=(u32)(i*16)<<16|16; memcpy(&caps[i*4+2],&w,4); caps[i*4+3]=0; } for(int i=0;i<8*16;i++) D[i]=(16+idx(600))|(1+idx(180))<<12|(200+idx(200))<<22; }
      auto regs=[&](float*P){ if(k<3){ c.x(21,(u64)P); c.x(18,(u64)D); c.x(23,G); float u=k==1?.02f:.03125f; u32 b; memcpy(&b,&u,4); c.x(k==1?24:25,b); c.x(27,0x3b808081); c.x(28,0xbf800000); } else { c.x(18,(u64)P); c.x(17,(u64)caps); c.x(21,(u64)D); c.x(24,8); c.x(23,0); } };
      memcpy(P1,P0,sizeof P0); memcpy(P2,P0,sizeof P0); regs(P1); i64 t0=tick(); c.run((u64)p); i64 t1=tick(); u64 a18=c.x(18)-(u64)P1,a23=c.x(23); regs(P2); i64 t2=tick(); s.f(c); i64 t3=tick(); if(round>20){ told+=t1-t0; tnew+=t3-t2; }
      if(k==3&&(a18!=c.x(18)-(u64)P2||(u32)a23!=(u32)c.x(23))){ printf("registers differ\n"); bad=1; }
      for(int i=0;i<N*4;i++){ if(std::isnan(P1[i])!=std::isnan(P2[i])) nans++; double e=fabs(P1[i]-P2[i]); if(e>worst) worst=e; sum+=e; cnt++; } }
    printf("%-17s original %6.2f us, PC version %6.2f us: %.1fx faster; largest difference %.6f of an 80-high shirt, average %.8f, NaN mismatches %d\n",s.name,told*1e6/q.QuadPart/379,tnew*1e6/q.QuadPart/379,(double)told/tnew,worst,sum/cnt,nans); if(worst>.02||nans) bad=1; }
  printf(bad?"NOT THE SAME\n":"all the same\n"); return bad; }
