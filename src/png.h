// A quick PNG reader for 8-bit RGB / RGBA pictures without interlacing (what the add-ons use). No dependencies.
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
#include <emmintrin.h>
namespace png{
using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t;
// inflate with a 64-bit bit buffer and lookup tables. Entry: length of the code (low 4 bits), 0 = code longer than the table; value above
struct Table{ static constexpr int B=11; u16 fast[1<<B]; u16 cnt[16],sym[288];
  bool make(const u8*l,int n){ memset(cnt,0,sizeof cnt); memset(fast,0,sizeof fast); for(int i=0;i<n;i++) cnt[l[i]]++; cnt[0]=0; u16 at[16]={},code[16]={}; int c=0; for(int i=1;i<16;i++){ at[i]=at[i-1]+cnt[i-1]; c=(c+cnt[i-1])<<1; code[i]=(u16)c; if(c+cnt[i]>(1<<i)) return false; }
    for(int i=0;i<n;i++) if(int k=l[i]){ sym[at[k]++]=(u16)i; int v=code[k]++; if(k<=B){ int r=0; for(int b=0;b<k;b++) r|=(v>>b&1)<<(k-1-b); for(;r<1<<B;r+=1<<k) fast[r]=(u16)(i<<4|k); } } return true; } };
struct Reader{ const u8*p,*e; u64 b=0; int n=0; bool bad=false; inline void fill(){ if(e-p>=8){ u64 v; memcpy(&v,p,8); b|=v<<n; int k=(63-n)>>3; p+=k; n+=k*8; } else while(n<=56){ if(p<e) b|=(u64)*p++<<n; else if(++over>8) bad=true; n+=8; } } int over=0;
  inline u32 take(int k){ u32 v=(u32)(b&((1ull<<k)-1)); b>>=k; n-=k; return v; }
  inline int code(const Table&t){ u32 f=t.fast[b&((1<<Table::B)-1)]; if(f){ int k=f&15; b>>=k; n-=k; return f>>4; } int c=0,first=0,ix=0; for(int l=1;l<16;l++){ c|=(int)take(1); int k=t.cnt[l]; if(c-k<first) return t.sym[ix+c-first]; ix+=k; first=(first+k)<<1; c<<=1; } bad=true; return -1; } };
// zlib data -> exactly `want` bytes; out must have 16 spare bytes at the end
inline bool unzip(const u8*in,size_t len,u8*out,size_t want){ static const u16 lb[29]={3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258},db[30]={1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577}; static const u8 lx[29]={0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0},dx[30]={0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13},ord[19]={16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};
  if(len<6||(in[0]&15)!=8||(in[1]&32)||(in[0]<<8|in[1])%31) return false; Reader r{in+2,in+len}; u8*o=out,*const oe=out+want; auto L=std::make_unique<Table>(),D=std::make_unique<Table>();
  for(bool last=false;!last;){ r.fill(); last=r.take(1); u32 type=r.take(2); if(type==3||r.bad) return false;
    if(type==0){ r.take(r.n&7); const u8*q=r.p-(r.n>>3)+0; if(r.over) return false; if(r.e-q<4) return false; u32 n=q[0]|q[1]<<8; if((n^0xffff)!=(u32)(q[2]|q[3]<<8)) return false; q+=4; if((size_t)(r.e-q)<n||(size_t)(oe-o)<n) return false; memcpy(o,q,n); o+=n; r.p=q+n; r.b=0; r.n=0; continue; }
    u8 l[320]={}; if(type==1){ for(int i=0;i<288;i++) l[i]=i<144?8:i<256?9:i<280?7:8; if(!L->make(l,288)) return false; memset(l,5,30); if(!D->make(l,30)) return false; }
    else { int nl=r.take(5)+257,nd=r.take(5)+1,nc=r.take(4)+4; if(nl>286||nd>30) return false; for(int i=0;i<nc;i++){ r.fill(); l[ord[i]]=(u8)r.take(3); } if(!D->make(l,19)) return false; Table&C=*L; C=*D; u8 a[320]={}; for(int i=0;i<nl+nd;){ r.fill(); int s=r.code(C); if(s<0||r.bad) return false; if(s<16){ a[i++]=(u8)s; continue; } int v=0,k; if(s==16){ if(!i) return false; v=a[i-1]; k=3+r.take(2); } else k=s==17?3+r.take(3):11+r.take(7); if(i+k>nl+nd) return false; while(k--) a[i++]=(u8)v; } u8 d[32]={}; memcpy(d,a+nl,nd); if(!L->make(a,nl)||!D->make(d,nd)) return false; }
    for(;;){ r.fill(); if(r.bad) return false; int s=r.code(*L); if(s<256){ if(s<0||o>=oe) return false; *o++=(u8)s; s=r.code(*L); if(s<256){ if(s<0||o>=oe) return false; *o++=(u8)s; continue; } r.fill(); }
      if(s==256) break; s-=257; if(s>=29) return false; size_t n=lb[s]+r.take(lx[s]); int k=r.code(*D); if(k<0||k>=30) return false; if(r.n<13) r.fill(); size_t d=db[k]+r.take(dx[k]); if(r.bad||d>(size_t)(o-out)||n>(size_t)(oe-o)) return false; const u8*f=o-d; if(d>=16){ u8*t=o; for(size_t i=0;i<n;i+=16){ _mm_storeu_si128((__m128i*)(t+i),_mm_loadu_si128((const __m128i*)(f+i))); } o+=n; } else while(n--) *o++=*f++; } }
  return o==oe; }
struct Head{ int w=0,h=0,ch=0; };
inline bool head(const u8*b,size_t n,Head&k){ static const u8 sig[8]={137,80,78,71,13,10,26,10}; if(n<33||memcmp(b,sig,8)||memcmp(b+12,"IHDR",4)) return false; auto be=[&](int i){ return (u32)b[i]<<24|b[i+1]<<16|b[i+2]<<8|b[i+3]; }; k.w=(int)be(16); k.h=(int)be(20); k.ch=b[25]==6?4:b[25]==2?3:0; return k.ch&&b[24]==8&&!b[26]&&!b[27]&&!b[28]&&k.w>=16&&k.h>=16&&k.w<=2048&&k.h<=2048; }
inline void row(int kind,u8*c,const u8*up,int n,int ch){ switch(kind){ case 1: for(int i=ch;i<n;i++) c[i]=(u8)(c[i]+c[i-ch]); break;
    case 2:{ int i=0; for(;i+16<=n;i+=16) _mm_storeu_si128((__m128i*)(c+i),_mm_add_epi8(_mm_loadu_si128((__m128i*)(c+i)),_mm_loadu_si128((const __m128i*)(up+i)))); for(;i<n;i++) c[i]=(u8)(c[i]+up[i]); break; }
    case 3: for(int i=0;i<n;i++) c[i]=(u8)(c[i]+(((i>=ch?c[i-ch]:0)+up[i])>>1)); break;
    case 4: if(ch==4){ __m128i z=_mm_setzero_si128(),a=z,d=z; for(int i=0;i<n;i+=4){ int u,x; memcpy(&u,up+i,4); memcpy(&x,c+i,4); __m128i b=_mm_unpacklo_epi8(_mm_cvtsi32_si128(u),z),pa=_mm_sub_epi16(b,d),pb=_mm_sub_epi16(a,d),pc=_mm_add_epi16(pa,pb); auto ab=[&](__m128i v){ return _mm_max_epi16(v,_mm_sub_epi16(z,v)); }; pa=ab(pa); pb=ab(pb); pc=ab(pc); __m128i m=_mm_min_epi16(pc,_mm_min_epi16(pa,pb)),ea=_mm_cmpeq_epi16(m,pa),eb=_mm_cmpeq_epi16(m,pb),p=_mm_or_si128(_mm_and_si128(ea,a),_mm_andnot_si128(ea,_mm_or_si128(_mm_and_si128(eb,b),_mm_andnot_si128(eb,d)))); d=b; a=_mm_and_si128(_mm_add_epi16(p,_mm_unpacklo_epi8(_mm_cvtsi32_si128(x),z)),_mm_set1_epi16(255)); x=_mm_cvtsi128_si32(_mm_packus_epi16(a,a)); memcpy(c+i,&x,4); } }
      else for(int i=0;i<n;i++){ int a=i>=ch?c[i-ch]:0,b=up[i],d=i>=ch?up[i-ch]:0,q=a+b-d,x=abs(q-a),y=abs(q-b),w=abs(q-d); c[i]=(u8)(c[i]+(x<=y&&x<=w?a:y<=w?b:d)); } break; } }
// the whole file -> RGBA rows, top first
inline bool decode(const std::vector<u8>&f,Head&k,std::vector<u8>&rgba){ if(!head(f.data(),f.size(),k)) return false; std::vector<u8> z; z.reserve(f.size()); for(size_t i=8;i+12<=f.size();){ u32 n=(u32)f[i]<<24|f[i+1]<<16|f[i+2]<<8|f[i+3]; if(n>f.size()-i-12) break; if(!memcmp(&f[i+4],"IDAT",4)) z.insert(z.end(),&f[i+8],&f[i+8]+n); else if(!memcmp(&f[i+4],"IEND",4)) break; i+=n+12; }
  size_t line=(size_t)k.w*k.ch,want=(line+1)*k.h; std::vector<u8> r(want+16); if(!unzip(z.data(),z.size(),r.data(),want)) return false; rgba.resize((size_t)k.w*k.h*4+16); std::vector<u8> none(line); const u8*up=none.data();
  for(int y=0;y<k.h;y++){ u8*s=r.data()+(line+1)*y,*c=s+1; if(*s>4) return false; row(*s,c,up,(int)line,k.ch); up=c; u8*o=rgba.data()+(size_t)y*k.w*4; if(k.ch==4) memcpy(o,c,line); else for(int x=0;x<k.w;x++){ o[x*4]=c[x*3]; o[x*4+1]=c[x*3+1]; o[x*4+2]=c[x*3+2]; o[x*4+3]=255; } } rgba.resize((size_t)k.w*k.h*4); return true; }
}
