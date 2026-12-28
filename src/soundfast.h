// The heavy loops of the sound library (FMOD): unpacking Ogg Vorbis music and voices, and mixing stereo sound, written for PC processors
// (plain SSE2, so every 64-bit CPU runs them). Each one replaces a loop or a function inside the library; everything around them stays the library's.
/* The unpacking follows libvorbis and libogg, which are under this licence:
Copyright (c) 2002-2020 Xiph.org Foundation

Redistribution and use in source and binary forms, with or without modification, are permitted provided that the following conditions are met:
- Redistributions of source code must retain the above copyright notice, this list of conditions and the following disclaimer.
- Redistributions in binary form must reproduce the above copyright notice, this list of conditions and the following disclaimer in the documentation and/or other materials provided with the distribution.
- Neither the name of the Xiph.org Foundation nor the names of its contributors may be used to endorse or promote products derived from this software without specific prior written permission.
THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE FOUNDATION OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE. */
#pragma once
#include "core.h"
#include <emmintrin.h>
namespace soundfast{
using V=__m128; using I=__m128i; using D=__m128d;
inline V L(const float*p){ return _mm_loadu_ps(p); } inline void S(float*p,V v){ _mm_storeu_ps(p,v); }
inline V rev(V v){ return _mm_shuffle_ps(v,v,_MM_SHUFFLE(0,1,2,3)); } inline V swap2(V v){ return _mm_shuffle_ps(v,v,_MM_SHUFFLE(2,3,0,1)); }
inline V evens(V a,V b){ return _mm_shuffle_ps(a,b,_MM_SHUFFLE(2,0,2,0)); } inline V odds(V a,V b){ return _mm_shuffle_ps(a,b,_MM_SHUFFLE(3,1,3,1)); }
inline V neg(V v){ return _mm_xor_ps(v,_mm_set1_ps(-0.f)); } inline V add(V a,V b){ return _mm_add_ps(a,b); } inline V sub(V a,V b){ return _mm_sub_ps(a,b); } inline V mul(V a,V b){ return _mm_mul_ps(a,b); }
inline V two(const float*a,const float*b){ return _mm_loadh_pi(_mm_loadl_pi(_mm_setzero_ps(),(const __m64*)a),(const __m64*)b); }

// ---- the inverse transform of Vorbis (mdct.c)
struct Mdct{ int n,log2n; float*trig; int*bitrev; };
// pairs (e,o) turned by (t0,t1): e*t0+o*t1, o*t0-e*t1
inline V turn(V d,V t){ const V flip=_mm_castsi128_ps(_mm_set_epi32((int)0x80000000,0,(int)0x80000000,0)); return add(mul(d,_mm_shuffle_ps(t,t,_MM_SHUFFLE(2,2,0,0))),_mm_xor_ps(mul(swap2(d),_mm_shuffle_ps(t,t,_MM_SHUFFLE(3,3,1,1))),flip)); }
inline void wing(const float*T,float*x,int points,int step){ float*a=x+points-8,*b=x+(points>>1)-8; do{
    V a1=L(a+4),b1=L(b+4),a0=L(a),b0=L(b); S(a+4,add(a1,b1)); S(a,add(a0,b0)); S(b+4,turn(sub(a1,b1),two(T+step,T))); S(b,turn(sub(a0,b0),two(T+3*step,T+2*step))); a-=8; b-=8; T+=4*step; }while(b>=x); }
inline void eight(float*x){ V l=L(x),h=L(x+4),s=add(l,h),d=sub(h,l); const V f=_mm_castsi128_ps(_mm_set_epi32(0,(int)0x80000000,(int)0x80000000,0)),g=_mm_castsi128_ps(_mm_set_epi32(0,0,(int)0x80000000,(int)0x80000000));
  S(x,add(_mm_movehl_ps(d,d),_mm_xor_ps(_mm_shuffle_ps(d,d,_MM_SHUFFLE(0,1,0,1)),f))); S(x+4,add(_mm_movehl_ps(s,s),_mm_xor_ps(_mm_movelh_ps(s,s),g))); }
constexpr float C1=0.9238795042037964f,C2=0.7071067690849304f,C3=0.3826834261417389f;
// even = e*A+o*B, odd = o*C+e*E for two pairs
inline V mix(V d,V ac,V be){ return add(mul(d,ac),mul(swap2(d),be)); }
inline void sixteen(float*x){ V a=L(x),b=L(x+4),c=L(x+8),e=L(x+12),d0=sub(c,a),d1=sub(e,b); S(x+8,add(c,a)); S(x+12,add(e,b));
  S(x,mix(d0,_mm_setr_ps(-C2,-C2,0,0),_mm_setr_ps(-C2,C2,-1,1))); S(x+4,mix(d1,_mm_setr_ps(C2,C2,1,1),_mm_setr_ps(-C2,C2,0,0))); eight(x); eight(x+8); }
inline void thirtytwo(float*x){ V d[4]; for(int i=0;i<4;i++){ V a=L(x+i*4),b=L(x+16+i*4); d[i]=sub(b,a); S(x+16+i*4,add(a,b)); }
  S(x,mix(d[0],_mm_setr_ps(-C1,-C1,-C2,-C2),_mm_setr_ps(-C3,C3,-C2,C2))); S(x+4,mix(d[1],_mm_setr_ps(-C3,-C3,0,0),_mm_setr_ps(-C1,C1,-1,1)));
  S(x+8,mix(d[2],_mm_setr_ps(C3,C3,C2,C2),_mm_setr_ps(-C1,C1,-C2,C2))); S(x+12,mix(d[3],_mm_setr_ps(C1,C1,1,1),_mm_setr_ps(-C3,C3,0,0))); sixteen(x); sixteen(x+16); }
inline void butterflies(const Mdct*m,float*x,int points){ int st=m->log2n-6; if(st>=1) wing(m->trig,x,points,4); for(int i=1;--st>0;i++) for(int j=0;j<(1<<i);j++) wing(m->trig,x+(points>>i)*j,points>>i,4<<i); for(int j=0;j<points;j+=32) thirtytwo(x+j); }
inline void bitreverse(const Mdct*m,float*x){ const int*bit=m->bitrev; const float*T=m->trig+m->n; float*w0=x,*w1=x+(m->n>>1),*base=w1; const V half=_mm_set1_ps(.5f); do{
    V p=two(base+bit[0],base+bit[2]),q=two(base+bit[1],base+bit[3]),t=L(T); // a0 a1 a0' a1' and b0 b1 b0' b1'
    V s=add(p,q),d=sub(p,q),sum=_mm_shuffle_ps(s,s,_MM_SHUFFLE(3,1,2,0)),dif=_mm_shuffle_ps(d,d,_MM_SHUFFLE(3,1,2,0)); // s0 s0' s1 s1' ; d0 d0' d1 d1'
    V r1=_mm_movelh_ps(sum,sum),r0=_mm_movehl_ps(dif,dif),h=mul(_mm_shuffle_ps(sum,dif,_MM_SHUFFLE(1,0,3,2)),half); // h1 h1' h0 h0'
    V t0=evens(t,t),t1=odds(t,t),r2=add(mul(r0,t1),mul(r1,t0)),r3=sub(mul(r1,t1),mul(r0,t0)),r=_mm_movelh_ps(r2,r3),h1=_mm_movelh_ps(h,h),h0=_mm_movehl_ps(h,h);
    V up=add(r,h),u=_mm_shuffle_ps(up,up,_MM_SHUFFLE(3,1,2,0)); V lo=sub(h1,r2),hi=sub(r3,h0),w=_mm_unpacklo_ps(lo,hi); S(w0,u); S(w1-4,_mm_shuffle_ps(w,w,_MM_SHUFFLE(1,0,3,2)));
    T+=4; bit+=4; w0+=4; w1-=4; }while(w0<w1); }
inline void inverse(const Mdct*m,const float*in,float*out){ const int n=m->n,n2=n>>1,n4=n>>2; const float*T0=m->trig;
  { const float*i=in+n2-8,*T=T0+n4; float*o=out+n2+n4; do{ o-=4; V a=L(i),b=L(i+4),x=odds(a,b),t=L(T); // x: i1 i3 i5 i7 -> i3 i1 i7 i5 wanted in this order: (3,1),(7,5)
      V d=swap2(x); t=_mm_shuffle_ps(t,t,_MM_SHUFFLE(1,0,3,2)); // T2 T3 T0 T1
      const V fo=_mm_castsi128_ps(_mm_set_epi32(0,(int)0x80000000,0,(int)0x80000000)); S(o,sub(_mm_xor_ps(mul(d,_mm_shuffle_ps(t,t,_MM_SHUFFLE(3,3,1,1))),fo),mul(x,_mm_shuffle_ps(t,t,_MM_SHUFFLE(2,2,0,0))))); i-=8; T+=4; }while(i>=in); }
  { const float*i=in+n2-8,*T=T0+n4; float*o=out+n2+n4; do{ T-=4; V x=evens(L(i),L(i+4)),d=rev(x),t=rev(L(T)); // d: i6 i4 i2 i0 ; t: T3 T2 T1 T0
      // even: d1*t0+d0*t1 ; odd: d1*t1-d0*t0
      const V fo=_mm_castsi128_ps(_mm_set_epi32((int)0x80000000,0,(int)0x80000000,0)); V e=_mm_shuffle_ps(d,d,_MM_SHUFFLE(3,3,1,1)),f=_mm_shuffle_ps(d,d,_MM_SHUFFLE(2,2,0,0)); S(o,add(mul(e,t),_mm_xor_ps(mul(f,swap2(t)),fo))); i-=8; o+=4; }while(i>=in); }
  butterflies(m,out+n2,n2); bitreverse(m,out);
  { float*o1=out+n2+n4,*o2=o1; const float*i=out,*T=T0+n2; do{ o1-=4; V a=L(i),b=L(i+4),t=L(T),u=L(T+4),e=evens(a,b),o=odds(a,b),te=evens(t,u),to=odds(t,u); S(o1,rev(sub(mul(e,to),mul(o,te)))); S(o2,neg(add(mul(e,te),mul(o,to)))); o2+=4; i+=8; T+=8; }while(i<o1); }
  { const float*i=out+n2+n4; float*o1=out+n4,*o2=o1; do{ o1-=4; i-=4; V v=L(i); S(o1,v); S(o2,neg(rev(v))); o2+=4; }while(o2<i); }
  { const float*i=out+n2+n4; float*o1=out+n2+n4,*o2=out+n2; do{ o1-=4; S(o1,rev(L(i))); i+=4; }while(o1>o2); } }

// ---- reading the packed numbers (bitwise.c, codebook.c)
struct Bits{ int byte,bit; u8*buffer,*ptr; int size; };
struct Book{ int dim,entries,used,pad; u64 q; float*values; u32*codes; int*index; u8*lengths; u32*first; int firstBits,longest; };
inline int look(const Bits*b,int bits){ if((u32)bits>32) return -1; const u32 mask=bits==32?~0u:(1u<<bits)-1; int need=b->bit+bits; if(b->byte>=b->size-4){ if(b->byte>b->size-((need+7)>>3)) return -1; if(!need) return 0; const u8*p=b->ptr; u64 v=p[0]; for(int i=1;need>8*i&&i<5;i++) v|=(u64)p[i]<<8*i; return (int)((u32)(v>>b->bit)&mask); }
  u32 w; memcpy(&w,b->ptr,4); u64 v=w|(u64)b->ptr[4]<<32; return (int)((u32)(v>>b->bit)&mask); }
inline void skip(Bits*b,int bits){ bits+=b->bit; if(b->byte>b->size-((bits+7)>>3)){ b->ptr=0; b->byte=b->size; b->bit=1; return; } b->ptr+=bits/8; b->byte+=bits/8; b->bit=bits&7; }
inline u32 backwards(u32 x){ x=_byteswap_ulong(x); x=(x>>4&0x0f0f0f0f)|(x<<4&0xf0f0f0f0); x=(x>>2&0x33333333)|(x<<2&0xcccccccc); return (x>>1&0x55555555)|(x<<1&0xaaaaaaaa); }
inline int entry(const Book*k,Bits*b){ int read=k->longest,lo,hi,v=look(b,k->firstBits); if(v>=0){ i32 e=(i32)k->first[v]; if(e>=0){ skip(b,k->lengths[(i64)e-1]); return e-1; } lo=(u32)e>>15&0x7fff; hi=k->used-(e&0x7fff); }else{ lo=0; hi=k->used; }
  v=look(b,read); while(v<0&&read>1) v=look(b,--read); if(v<0) return -1; const u32 word=backwards((u32)v); while(hi-lo>1){ int p=(hi-lo)>>1; if(k->codes[lo+p]>word) hi-=p; else lo+=p; }
  if(k->lengths[lo]<=read){ skip(b,k->lengths[lo]); return lo; } skip(b,read); return -1; }
inline int addVectors(const Book*k,float**a,int offset,int ch,Bits*b,int n){ if(k->used<1) return 0; int c=0,i=offset/ch,end=(int)((u32)offset+(u32)n)/ch; while(i<end){ int e=entry(k,b); if(e==-1) return -1; const int dim=k->dim; const float*t=k->values+e*dim;
    if(ch==2&&!c&&!(dim&1)){ float*l=a[0],*r=a[1]; for(int j=0;j<dim;j+=2,i++){ l[i]+=t[j]; r[i]+=t[j+1]; } } else for(int j=0;j<dim;j++){ a[c][i]+=t[j]; if(++c==ch){ c=0; i++; } } } return 0; }

// ---- the loudness curve (floor1.c); steps: 256 factors, from the library
inline const float*steps=0;
inline int curve(u8*vb,u8*lk,const int*memo,float*d){ u8*ci=*(u8**)(**(u8***)(vb+0x50)+0x20); int n=((int*)ci)[*(int*)(vb+0x2c)]/2; if(!memo){ memset(d,0,(size_t)(i64)n*4); return 0; }
  u8*info=*(u8**)(lk+0x410); const int posts=*(int*)(lk+0x400),mult=*(int*)(info+0x340),*order=(int*)lk,*place=(int*)(info+0x344); int hx=0,lx=0,ly=memo[0]*mult;
  for(int j=1;j<posts;j++){ int cur=order[j],hy=memo[cur]; if(hy&~0x7fff) continue; hx=place[cur]; hy*=mult; int dy=hy-ly,adx=hx-lx,base=adx?dy/adx:0,sy=(dy>>31)|1,ady=abs(dy)-abs(base*adx),end=std::min(n,hx),x=lx,y=ly,err=0;
    if(end>x) for(;;){ d[x]*=steps[y]; if(++x>=end) break; err+=ady; y+=base; if(err>=adx){ err-=adx; y+=sy; } } lx=hx; ly=hy; }
  V s=_mm_set1_ps(hx<n?steps[ly]:0); int j=hx; for(;j+4<=n;j+=4) S(d+j,mul(L(d+j),s)); for(;j<n;j++) d[j]*=steps[ly]; return 1; }

// ---- joining the pieces (block.c, mapping0.c, vorbisfile.c)
inline void overlap(float*d,const float*p,const float*w,int last,int n){ int i=0; for(;i+4<=n;i+=4) S(d+i,add(mul(L(d+i),rev(L(w+last-i-3))),mul(L(p+i),L(w+i)))); for(;i<n;i++) d[i]=d[i]*w[last-i]+p[i]*w[i]; }
inline void copy(float*d,const float*p,i64 n){ if(n>0) memmove(d,p,(size_t)n*4); }
inline void couple(float*m,float*a,i64 n){ const V z=_mm_setzero_ps(),sg=_mm_set1_ps(-0.f); i64 i=0; for(;i+4<=n;i+=4){ V x=L(m+i),y=L(a+i),px=_mm_cmpgt_ps(x,z),py=_mm_cmpgt_ps(y,z),f=_mm_and_ps(px,sg),A=add(x,_mm_xor_ps(y,f)),B=sub(x,_mm_xor_ps(y,f)); S(m+i,_mm_or_ps(_mm_and_ps(py,x),_mm_andnot_ps(py,B))); S(a+i,_mm_or_ps(_mm_and_ps(py,A),_mm_andnot_ps(py,x))); }
  for(;i<n;i++){ float x=m[i],y=a[i]; if(x>0){ if(y>0) a[i]=x-y; else{ a[i]=x; m[i]=x+y; } }else{ if(y>0) a[i]=y+x; else{ a[i]=x; m[i]=x-y; } } } }
inline I whole(V v){ v=mul(v,_mm_set1_ps(32768.f)); v=_mm_and_ps(v,_mm_cmpord_ps(v,v)); v=_mm_min_ps(_mm_max_ps(v,_mm_set1_ps(-40000.f)),_mm_set1_ps(40000.f)); I t=_mm_cvttps_epi32(v); V f=_mm_cvtepi32_ps(t); t=_mm_add_epi32(t,_mm_castps_si128(_mm_cmplt_ps(v,f))); f=sub(v,_mm_cvtepi32_ps(t)); return _mm_sub_epi32(t,_mm_castps_si128(_mm_cmpge_ps(f,_mm_set1_ps(.5f)))); } // floor(v*32768+0.5)
inline void toShorts(float*const*pcm,short*o,i64 ch,i64 n){ for(i64 c=0;c<ch;c++){ if(ch==2&&c==0){ const float*l=pcm[0],*r=pcm[1]; i64 i=0; for(;i+4<=n;i+=4){ I a=whole(L(l+i)),b=whole(L(r+i)); _mm_storeu_si128((I*)(o+i*2),_mm_packs_epi32(_mm_unpacklo_epi32(a,b),_mm_unpackhi_epi32(a,b))); } for(;i<n;i++){ I a=whole(_mm_load_ss(l+i)),b=whole(_mm_load_ss(r+i)); o[i*2]=(short)_mm_cvtsi128_si32(_mm_packs_epi32(a,a)); o[i*2+1]=(short)_mm_cvtsi128_si32(_mm_packs_epi32(b,b)); } return; }
    const float*p=pcm[c]; i64 i=0; for(;i+4<=n;i+=4){ I a=whole(L(p+i)); a=_mm_packs_epi32(a,a); short t[8]; _mm_storeu_si128((I*)t,a); for(int k=0;k<4;k++) o[(i+k)*ch+c]=t[k]; } for(;i<n;i++){ I a=whole(_mm_load_ss(p+i)); o[i*ch+c]=(short)_mm_cvtsi128_si32(_mm_packs_epi32(a,a)); } } }

// ---- FMOD's own stereo loops
// 16-bit stereo read at another speed: each value is taken between two neighbours. at: 32 bits whole, 32 bits part
inline void resample(float*o,u32 n,const short*src,u64*at,const u64*step){ u64 p=*at; const u64 st=*step; const V part=_mm_set1_ps(2.3283064365386963e-10f),scale=_mm_set1_ps(3.0517578125e-05f),one=_mm_set1_ps(1.f);
  auto frac=[](u64 q){ return _mm_cvtsi64_ss(_mm_setzero_ps(),(i64)(u32)q); }; auto load=[&](u64 q){ u32 i=(u32)(q>>32)*2; // the index wraps like the library's
    I a; if(i<0xfffffffcu) a=_mm_loadl_epi64((const I*)(src+i)); else a=_mm_set_epi16(0,0,0,0,src[i+3u],src[i+2u],src[i|1u],src[i]); return a; };
  auto put=[&](I a,I b,V f){ I w=_mm_unpacklo_epi64(a,b); V lo=_mm_cvtepi32_ps(_mm_srai_epi32(_mm_unpacklo_epi16(w,w),16)),hi=_mm_cvtepi32_ps(_mm_srai_epi32(_mm_unpackhi_epi16(w,w),16)),x=_mm_movelh_ps(lo,hi),y=_mm_movehl_ps(hi,lo); f=mul(f,part); return mul(add(mul(sub(one,f),x),mul(f,y)),scale); };
  for(;n>=2;n-=2,o+=4){ u64 q=p+st; V f=_mm_unpacklo_ps(frac(p),frac(q)); S(o,put(load(p),load(q),_mm_unpacklo_ps(f,f))); p=q+st; } if(n){ V f=frac(p),r=put(load(p),_mm_setzero_si128(),_mm_shuffle_ps(f,f,0)); _mm_storel_pi((__m64*)o,r); p+=st; } *at=p; }
inline void mixStereo(const float*in,float*out,u32 n,const float*m,u32 outCh,bool clear){ if(clear) memset(out,0,(u64)(u32)(n*outCh)*4); const V a=_mm_setr_ps(m[0],m[32],m[0],m[32]),b=_mm_setr_ps(m[1],m[33],m[1],m[33]); auto one=[&](V v){ return add(mul(_mm_shuffle_ps(v,v,_MM_SHUFFLE(2,2,0,0)),a),mul(_mm_shuffle_ps(v,v,_MM_SHUFFLE(3,3,1,1)),b)); };
  for(;n>=4;n-=4,in+=8,out+=8){ V x=one(L(in)),y=one(L(in+4)); S(out,add(x,L(out))); S(out+4,add(y,L(out+4))); } for(;n;n--,in+=2,out+=2){ V z=_mm_setzero_ps(); _mm_storel_pi((__m64*)out,add(one(_mm_loadl_pi(z,(const __m64*)in)),_mm_loadl_pi(z,(const __m64*)out))); } }

// where they go. to=0: the whole function (returns to its caller), else the library carries on there
struct Spot{ u32 at,to; const char*name; void(*f)(Cpu&); };
#define F(i) ((float*)c.x(i))
inline const Spot spots[]={
  {0xd3d40,0,"sound transform",[](Cpu&c){ inverse((Mdct*)c.x(0),F(1),F(2)); }},
  {0xd1c14,0,"sound number",[](Cpu&c){ c.x(0,(u32)entry((Book*)c.x(0),(Bits*)c.x(1))); }},
  {0xd2090,0,"sound vectors",[](Cpu&c){ c.x(0,(u32)addVectors((Book*)c.x(0),(float**)c.x(1),(int)c.x(2),(int)c.x(3),(Bits*)c.x(4),(int)c.x(5))); }},
  {0xd293c,0,"sound curve",[](Cpu&c){ c.x(0,(u32)curve((u8*)c.x(0),(u8*)c.x(1),(int*)c.x(2),F(3))); }},
  {0xd14e4,0xd163c,"sound join 1",[](Cpu&c){ overlap(F(11),F(8),F(0),(int)c.x(12),(int)c.x(27)); }},
  {0xd1558,0xd163c,"sound join 2",[](Cpu&c){ int n=std::max(0,(int)c.x(24)); overlap(F(10),F(12),F(0),(int)c.x(13),n); copy(F(10)+n,F(12)+n,(i64)c.x(23)-n); }},
  {0xd15d4,0xd163c,"sound join 3",[](Cpu&c){ overlap(F(11),F(8),F(0),(int)c.x(12),(int)c.x(24)); }},
  {0xd160c,0xd163c,"sound join 4",[](Cpu&c){ overlap(F(10),F(8),F(0),(int)c.x(12),(int)c.x(24)); }},
  {0xd1648,0xd1660,"sound join 5",[](Cpu&c){ copy(F(9),F(8),(i64)c.x(22)); }},
  {0xd3964,0xd39c8,"sound couple",[](Cpu&c){ couple(F(10),F(11),(i64)c.x(9)); }},
  {0xd7aec,0xd7bf4,"sound to 16 bits",[](Cpu&c){ toShorts((float*const*)c.x(9),(short*)c.x(22),(i64)c.x(24),(i64)c.x(19)); }},
  {0x993c4,0,"sound speed",[](Cpu&c){ resample(F(0),(u32)c.x(1),(short*)c.x(2),(u64*)c.x(3),(u64*)c.x(4)); }},
  {0x833dc,0,"sound mix",[](Cpu&c){ mixStereo(F(0),F(1),(u32)c.x(2),F(3),(u32)c.x(5),(u32)c.x(6)!=0); }}};
#undef F
// only this exact library is changed; another version keeps its own loops
inline const u32 pieces[][2]={{0x833dc,0x8352c},{0x993c4,0x99648},{0xcfe64,0xcff90},{0xd1344,0xd2158},{0xd293c,0xd2aa0},{0xd3710,0xd4790},{0xd7888,0xd7c24}}; constexpr u64 KNOWN=0xa7cc7b774afb485bull;
inline u64 sum(u64 base){ u64 h=14695981039346656037ull; for(auto&p:pieces) for(u32 a=p[0];a<p[1];a+=4) h=(h^*(u32*)(base+a))*1099511628211ull; return h; }
inline int install(u64 base,u64 size){ if(getenv("NO_FAST_SOUND")||size<0x110000||sum(base)!=KNOWN) return 0; steps=(const float*)(base+0x104a48); int n=0;
  for(auto&s:spots){ u32*p=(u32*)(base+s.at); u64 t=stub(s.name,s.f); p[0]=*(u32*)t; p[1]=s.to?0x14000000|((s.to-s.at-4)/4):0xD65F03C0; n++; } return n; }
}
