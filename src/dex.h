#pragma once
// Reader for Android .dex files (the compiled Java of an APK). Used to run the modded APK's own menu code.
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <unordered_map>
#include <stdexcept>

namespace dex {
using s8=int8_t; using s16=int16_t; using u8=uint8_t; using u16=uint16_t; using u32=uint32_t; using u64=uint64_t; using s32=int32_t; using s64=int64_t;
inline u32 uleb(const u8*&p){ u32 r=0; int s=0; for(;;){ u8 b=*p++; r|=u32(b&0x7f)<<s; s+=7; if(b<0x80) return r; } }
inline s32 sleb(const u8*&p){ s32 r=0; int s=0; u8 b; do{ b=*p++; r|=s32(b&0x7f)<<s; s+=7; } while(b&0x80); if(s<32&&(b&0x40)) r|=-(1<<s); return r; }
// modified UTF-8 -> UTF-16
inline std::u16string mutf8(const u8* p){ std::u16string o; while(*p){ u8 a=*p++; if(a<0x80) o+=char16_t(a); else if((a&0xe0)==0xc0){ u8 b=*p++; o+=char16_t(((a&0x1f)<<6)|(b&0x3f)); } else { u8 b=*p++, c=*p++; o+=char16_t(((a&0x0f)<<12)|((b&0x3f)<<6)|(c&0x3f)); } } return o; }
inline std::string narrow(const std::u16string&s){ std::string o; for(char16_t c:s){ if(c<0x80) o+=char(c); else if(c<0x800){ o+=char(0xc0|(c>>6)); o+=char(0x80|(c&63)); } else { o+=char(0xe0|(c>>12)); o+=char(0x80|((c>>6)&63)); o+=char(0x80|(c&63)); } } return o; }

struct Try{ u32 start; u16 count; u16 handler; };
struct Code{ u16 regs=0, ins=0, outs=0; const u16* insns=nullptr; u32 n=0; std::vector<Try> tries; const u8* handlers=nullptr; };
struct MethodDef{ u32 idx; u32 flags; u32 codeOff; };
struct FieldDef{ u32 idx; u32 flags; };
struct ClassDef{ u32 cls, flags, super, ifaces, src, annos, data, statics; std::vector<FieldDef> sfields, ifields; std::vector<MethodDef> direct, virt; bool parsed=false; };
struct Proto{ std::string shorty, ret; std::vector<std::string> params; std::string desc; };
struct FieldId{ std::string cls, name, type; };
struct MethodId{ std::string cls, name; u32 proto; };

struct File {
  std::vector<u8> data; const u8* b=nullptr;
  std::vector<u32> strOff; std::vector<std::string> types; std::vector<Proto> protos; std::vector<FieldId> fields; std::vector<MethodId> methods; std::vector<ClassDef> classes;
  std::unordered_map<std::string,u32> classIndex;
  mutable std::unordered_map<u32,std::u16string> strCache;
  u32 rd32(u32 o) const { u32 v; memcpy(&v,b+o,4); return v; }
  u16 rd16(u32 o) const { u16 v; memcpy(&v,b+o,2); return v; }
  std::string str8(u32 i) const { const u8*p=b+strOff[i]; uleb(p); return narrow(mutf8(p)); }
  const std::u16string& str16(u32 i) const { auto it=strCache.find(i); if(it!=strCache.end()) return it->second; const u8*p=b+strOff[i]; uleb(p); return strCache[i]=mutf8(p); }
  bool load(std::vector<u8> d){
    data=std::move(d); b=data.data(); if(data.size()<0x70||memcmp(b,"dex\n",4)) return false;
    u32 sn=rd32(56),so=rd32(60),tn=rd32(64),to=rd32(68),pn=rd32(72),po=rd32(76),fn=rd32(80),fo=rd32(84),mn=rd32(88),mo=rd32(92),cn=rd32(96),co=rd32(100);
    strOff.resize(sn); for(u32 i=0;i<sn;i++) strOff[i]=rd32(so+4*i);
    types.resize(tn); for(u32 i=0;i<tn;i++) types[i]=str8(rd32(to+4*i));
    protos.resize(pn); for(u32 i=0;i<pn;i++){ Proto&p=protos[i]; p.shorty=str8(rd32(po+12*i)); p.ret=types[rd32(po+12*i+4)]; u32 pl=rd32(po+12*i+8); if(pl){ u32 n=rd32(pl); for(u32 k=0;k<n;k++) p.params.push_back(types[rd16(pl+4+2*k)]); } p.desc="("; for(auto&s:p.params) p.desc+=s; p.desc+=")"+p.ret; }
    fields.resize(fn); for(u32 i=0;i<fn;i++){ fields[i]={types[rd16(fo+8*i)],str8(rd32(fo+8*i+4)),types[rd16(fo+8*i+2)]}; }
    methods.resize(mn); for(u32 i=0;i<mn;i++){ methods[i]={types[rd16(mo+8*i)],str8(rd32(mo+8*i+4)),rd16(mo+8*i+2)}; }
    classes.resize(cn); for(u32 i=0;i<cn;i++){ ClassDef&c=classes[i]; const u32 o=co+32*i; c.cls=rd32(o); c.flags=rd32(o+4); c.super=rd32(o+8); c.ifaces=rd32(o+12); c.src=rd32(o+16); c.annos=rd32(o+20); c.data=rd32(o+24); c.statics=rd32(o+28); classIndex[types[c.cls]]=i; }
    return true; }
  ClassDef& cls(u32 i){ ClassDef&c=classes[i]; if(!c.parsed){ c.parsed=true; if(c.data){ const u8*p=b+c.data; u32 sf=uleb(p),inf=uleb(p),dm=uleb(p),vm=uleb(p); u32 x=0;
        for(u32 k=0;k<sf;k++){ x=k?x+uleb(p):uleb(p); c.sfields.push_back({x,uleb(p)}); }
        for(u32 k=0;k<inf;k++){ x=k?x+uleb(p):uleb(p); c.ifields.push_back({x,uleb(p)}); }
        for(u32 k=0;k<dm;k++){ x=k?x+uleb(p):uleb(p); u32 f=uleb(p); c.direct.push_back({x,f,uleb(p)}); }
        for(u32 k=0;k<vm;k++){ x=k?x+uleb(p):uleb(p); u32 f=uleb(p); c.virt.push_back({x,f,uleb(p)}); } } } return c; }
  std::vector<std::string> interfaces(const ClassDef&c) const { std::vector<std::string> v; if(c.ifaces){ u32 n=rd32(c.ifaces); for(u32 k=0;k<n;k++) v.push_back(types[rd16(c.ifaces+4+2*k)]); } return v; }
  Code code(u32 off) const { Code c; if(!off) return c; c.regs=rd16(off); c.ins=rd16(off+2); c.outs=rd16(off+4); u16 tries=rd16(off+6); c.n=rd32(off+12); c.insns=(const u16*)(b+off+16);
    if(tries){ u32 t=off+16+c.n*2; if(c.n&1) t+=2; for(u16 k=0;k<tries;k++) c.tries.push_back({rd32(t+8*k),rd16(t+8*k+4),rd16(t+8*k+6)}); c.handlers=b+t+8*tries; } return c; }
};

// encoded_value (static field initial values, annotations): kind + raw bits / index
struct EncVal{ int type=-1; u64 bits=0; u32 idx=0; std::vector<EncVal> arr; };
inline EncVal readEnc(const u8*&p){ EncVal v; u8 h=*p++; int t=h&0x1f, a=h>>5; v.type=t; auto raw=[&](int n,bool sign){ u64 x=0; for(int i=0;i<n;i++) x|=u64(p[i])<<(8*i); p+=n; if(sign&&n<8&&(x>>(8*n-1)&1)) x|=~0ull<<(8*n); return x; };
  switch(t){ case 0x00: v.bits=(u64)(int64_t)(int8_t)*p++; break; case 0x02: case 0x04: case 0x06: v.bits=raw(a+1,true); break; case 0x03: v.bits=raw(a+1,false); break;
    case 0x10: v.bits=raw(a+1,false)<<(8*(3-a)); break; case 0x11: v.bits=raw(a+1,false)<<(8*(7-a)); break;
    case 0x15: case 0x16: case 0x17: case 0x18: case 0x19: case 0x1a: case 0x1b: v.idx=(u32)raw(a+1,false); break;
    case 0x1c:{ u32 n=uleb(p); for(u32 i=0;i<n;i++) v.arr.push_back(readEnc(p)); break; }
    case 0x1d:{ uleb(p); u32 n=uleb(p); for(u32 i=0;i<n;i++){ uleb(p); readEnc(p); } break; }
    case 0x1e: break; case 0x1f: v.bits=a; break; } return v; }
}
