// The heavy loops of the game's cloth step, written for PC processors (plain SSE2, so every 64-bit CPU runs them).
// Each one replaces a loop inside the game's own function; everything around the loops stays the game's.
#pragma once
#include "core.h"
#include <emmintrin.h>
namespace clothfast{
using V=__m128; using I=__m128i;
inline V weights(u32 w){ I z=_mm_setzero_si128(),b=_mm_cvtsi32_si128((int)w); return _mm_mul_ps(_mm_cvtepi32_ps(_mm_unpacklo_epi16(_mm_unpacklo_epi8(b,z),z)),_mm_castsi128_ps(_mm_set1_epi32(0x3b808081))); } // 4 bytes -> 0..1
template<int L> inline V lane(V v){ return _mm_shuffle_ps(v,v,_MM_SHUFFLE(L,L,L,L)); }
// Pairs of cloth points are pulled to their distance (or, Min: pushed apart when closer than that). 48 bytes hold 8 pairs:
// 8 words (distance 10 bits, first point 12 bits, step to the second 10 bits; the two groups of 4 alternate), then 4x4 weight bytes.
template<bool Min> inline void pairs(u8*P,const u8*d,int count,float unit){ const V u=_mm_set1_ps(unit),one=_mm_set1_ps(-1.f); 
  do{ float*a[2][4],*b[2][4]; V ra[2][4],rb[2][4]; const u32*w=(const u32*)d,*wt=w+8;
    for(int g=0;g<2;g++){ for(int k=0;k<4;k++){ u32 q=w[k*2+g],i=(q>>10)&0xfff; a[g][k]=(float*)(P+(u64)i*16); b[g][k]=(float*)(P+(u64)(i+(q>>22))*16); }
      I n=g?_mm_set_epi32(w[7]&1023,w[5]&1023,w[3]&1023,w[1]&1023):_mm_set_epi32(w[6]&1023,w[4]&1023,w[2]&1023,w[0]&1023); V rest=_mm_mul_ps(_mm_cvtepi32_ps(n),u);
      V p0=_mm_loadu_ps(a[g][0]),p1=_mm_loadu_ps(a[g][1]),p2=_mm_loadu_ps(a[g][2]),p3=_mm_loadu_ps(a[g][3]),q0=_mm_loadu_ps(b[g][0]),q1=_mm_loadu_ps(b[g][1]),q2=_mm_loadu_ps(b[g][2]),q3=_mm_loadu_ps(b[g][3]);
      V d0=_mm_sub_ps(q0,p0),d1=_mm_sub_ps(q1,p1),d2=_mm_sub_ps(q2,p2),d3=_mm_sub_ps(q3,p3),x=d0,y=d1,z=d2,t=d3; _MM_TRANSPOSE4_PS(x,y,z,t);
      V l2=_mm_add_ps(_mm_add_ps(_mm_mul_ps(x,x),_mm_mul_ps(y,y)),_mm_add_ps(_mm_mul_ps(z,z),_mm_mul_ps(t,t))),r=_mm_rsqrt_ps(l2),want=Min?_mm_max_ps(rest,_mm_mul_ps(l2,r)):rest,f=_mm_add_ps(one,_mm_mul_ps(want,r));
      V s=_mm_mul_ps(weights(wt[g*2]),f),v=_mm_mul_ps(weights(wt[g*2+1]),f);
      ra[g][0]=_mm_sub_ps(p0,_mm_mul_ps(d0,lane<0>(s))); ra[g][1]=_mm_sub_ps(p1,_mm_mul_ps(d1,lane<1>(s))); ra[g][2]=_mm_sub_ps(p2,_mm_mul_ps(d2,lane<2>(s))); ra[g][3]=_mm_sub_ps(p3,_mm_mul_ps(d3,lane<3>(s)));
      rb[g][0]=_mm_add_ps(q0,_mm_mul_ps(d0,lane<0>(v))); rb[g][1]=_mm_add_ps(q1,_mm_mul_ps(d1,lane<1>(v))); rb[g][2]=_mm_add_ps(q2,_mm_mul_ps(d2,lane<2>(v))); rb[g][3]=_mm_add_ps(q3,_mm_mul_ps(d3,lane<3>(v))); }
    // written back in the game's order, in case a point is in the batch twice
    for(int g=0;g<2;g++) for(int k=0;k<4;k++) _mm_storeu_ps(a[g][k],ra[g][k]); for(int g=0;g<2;g++) for(int k=0;k<4;k++) _mm_storeu_ps(b[g][k],rb[g][k]);
    d+=48; }while(--count>0); }
inline void get3(float*const p[4],V&x,V&y,V&z,V&w){ x=_mm_loadu_ps(p[0]); y=_mm_loadu_ps(p[1]); z=_mm_loadu_ps(p[2]); w=_mm_loadu_ps(p[3]); _MM_TRANSPOSE4_PS(x,y,z,w); }
inline void put3(float*const p[4],V x,V y,V z){ V xy=_mm_unpacklo_ps(x,y),XY=_mm_unpackhi_ps(x,y); auto one=[](float*q,V a,V c){ _mm_storel_pi((__m64*)q,a); _mm_store_ss(q+2,c); }; one(p[0],xy,z); one(p[1],_mm_movehl_ps(xy,xy),lane<1>(z)); one(p[2],XY,lane<2>(z)); one(p[3],_mm_movehl_ps(XY,XY),lane<3>(z)); }
// Cloth points are kept outside the body, which is made of capsules (two end points, two radii).
inline void capsules(u8*P,const u8*caps,const u8*list,int n){ const V zero=_mm_setzero_ps(); const float*ends=(const float*)P;
  for(int c=0;c<n;c++,caps+=16,ends+=8){ const float r0=((const float*)caps)[0],r1=((const float*)caps)[1]; const u32 word=((const u32*)caps)[2]; const V dr=_mm_set1_ps(r1-r0),A=_mm_loadu_ps(ends);
    V ax=_mm_sub_ps(_mm_loadu_ps(ends+4),A),q=_mm_mul_ps(ax,ax); q=_mm_add_ps(q,_mm_shuffle_ps(q,q,_MM_SHUFFLE(2,3,0,1))); q=_mm_add_ps(q,_mm_movehl_ps(q,q)); const V l2=lane<0>(q);
    const V inv=_mm_andnot_ps(_mm_cmpeq_ps(l2,zero),_mm_rsqrt_ps(l2)),len=_mm_mul_ps(l2,inv); ax=_mm_mul_ps(ax,inv); const V k=_mm_sub_ps(l2,_mm_mul_ps(dr,dr)),lean=_mm_mul_ps(_mm_and_ps(_mm_cmpgt_ps(k,zero),_mm_rsqrt_ps(k)),dr),slope=_mm_mul_ps(dr,inv),R0=_mm_set1_ps(r0);
    const V Ax=lane<0>(A),Ay=lane<1>(A),Az=lane<2>(A),Dx=lane<0>(ax),Dy=lane<1>(ax),Dz=lane<2>(ax); const u64*d=(const u64*)(list+(word>>16)*4);
    for(int left=((int)(word&0xffff)+7)/8*2;left>0;left--,d+=2){ // 4 points at a time; the game always finishes a set of 8
      float*v[4],*e[4],*f[4]; const u32 w[4]={(u32)d[0],(u32)(d[0]>>32),(u32)d[1],(u32)(d[1]>>32)}; for(int i=0;i<4;i++){ u8*b=P+(u64)(w[i]&0xfff)*16; v[i]=(float*)b; e[i]=(float*)(b+(u64)((w[i]>>12)&0x3ff)*16); f[i]=(float*)(b+(u64)(w[i]>>22)*16); }
      V x,y,z,u; get3(v,x,y,z,u); V tx=_mm_sub_ps(x,Ax),ty=_mm_sub_ps(y,Ay),tz=_mm_sub_ps(z,Az),t=_mm_add_ps(_mm_add_ps(_mm_mul_ps(tx,Dx),_mm_mul_ps(ty,Dy)),_mm_mul_ps(tz,Dz));
      tx=_mm_sub_ps(tx,_mm_mul_ps(Dx,t)); ty=_mm_sub_ps(ty,_mm_mul_ps(Dy,t)); tz=_mm_sub_ps(tz,_mm_mul_ps(Dz,t)); V side=_mm_sqrt_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(tx,tx),_mm_mul_ps(ty,ty)),_mm_mul_ps(tz,tz)));
      t=_mm_max_ps(zero,_mm_min_ps(len,_mm_add_ps(t,_mm_mul_ps(side,lean)))); V cx=_mm_add_ps(Ax,_mm_mul_ps(Dx,t)),cy=_mm_add_ps(Ay,_mm_mul_ps(Dy,t)),cz=_mm_add_ps(Az,_mm_mul_ps(Dz,t)),R=_mm_add_ps(_mm_mul_ps(t,slope),R0);
      V nx=_mm_sub_ps(x,cx),ny=_mm_sub_ps(y,cy),nz=_mm_sub_ps(z,cz),s=_mm_rsqrt_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(nx,nx),_mm_mul_ps(ny,ny)),_mm_mul_ps(nz,nz))); nx=_mm_mul_ps(nx,s); ny=_mm_mul_ps(ny,s); nz=_mm_mul_ps(nz,s);
      cx=_mm_add_ps(cx,_mm_mul_ps(nx,R)); cy=_mm_add_ps(cy,_mm_mul_ps(ny,R)); cz=_mm_add_ps(cz,_mm_mul_ps(nz,R)); V pl=_mm_add_ps(_mm_add_ps(_mm_mul_ps(nx,cx),_mm_mul_ps(ny,cy)),_mm_mul_ps(nz,cz));
      V ex,ey,ez,fx,fy,fz; get3(e,ex,ey,ez,u); get3(f,fx,fy,fz,u); auto in=[&](V a,V b,V c){ return _mm_min_ps(zero,_mm_sub_ps(_mm_add_ps(_mm_add_ps(_mm_mul_ps(nx,a),_mm_mul_ps(ny,b)),_mm_mul_ps(nz,c)),pl)); }; V g=in(ex,ey,ez),h=in(fx,fy,fz);
      put3(e,_mm_sub_ps(ex,_mm_mul_ps(nx,g)),_mm_sub_ps(ey,_mm_mul_ps(ny,g)),_mm_sub_ps(ez,_mm_mul_ps(nz,g))); put3(f,_mm_sub_ps(fx,_mm_mul_ps(nx,h)),_mm_sub_ps(fy,_mm_mul_ps(ny,h)),_mm_sub_ps(fz,_mm_mul_ps(nz,h))); } } }
inline float asFloat(u64 v){ u32 u=(u32)v; float f; memcpy(&f,&u,4); return f; }
inline void pull(Cpu&c){ pairs<false>((u8*)c.x(21),(const u8*)c.x(18),(int)c.x(23),asFloat(c.x(25))); }
inline void push(Cpu&c){ pairs<true>((u8*)c.x(21),(const u8*)c.x(18),(int)c.x(23),asFloat(c.x(24))); }
inline void body(Cpu&c){ int n=(int)c.x(24); u64 P=c.x(18); capsules((u8*)P,(const u8*)c.x(17),(const u8*)c.x(21),n); if(n>0){ c.x(18,P+(u64)n*32); c.x(23,(u64)(u32)n); } }
struct Spot{ u32 at,end; const char*name; void(*f)(Cpu&); u32 first,last; }; // first/last: the game's instructions there, so another version is left alone
inline const Spot spots[]={{0xd6eaf4,0xd6ee18,"cloth pull",pull,0x2A1703E0,0},{0xd6ee80,0xd6f1b4,"cloth push",push,0x2A1703E0,0},{0xd6f20c,0xd6f530,"cloth pull again",pull,0x2A1703E0,0},{0xd6f590,0xd6fa30,"cloth body",body,0xAA1203F0,0}};
inline int install(u64 base){ if(getenv("NO_FAST_CLOTH")) return 0; for(auto&s:spots) if(*(u32*)(base+s.at)!=s.first||*(u32*)(base+s.end)!=0xA8C147F0/*ldp x16,x17,[sp],#16*/) return 0;
  for(auto&s:spots){ u32*p=(u32*)(base+s.at); u64 t=stub(s.name,s.f); p[0]=0x58000090; /*ldr x16,+16*/ p[1]=0xD63F0200; /*blr x16*/ p[2]=0x14000000|((s.end-s.at-8)/4); /*b end*/ p[3]=0xD503201F; memcpy(p+4,&t,8); } return 4; }
}
