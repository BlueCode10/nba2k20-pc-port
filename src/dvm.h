#pragma once
#pragma push_macro("N")
#pragma push_macro("D")
#undef N
#undef D
// A small Dalvik bytecode interpreter: runs the modded APK's own menu code (read from the user's APK at start-up)
// with the Java / Android library parts it uses re-created natively. Nothing of the APK is stored in this program.
#include "dex.h"
#include <functional>
#include <memory>
#include <cmath>
#include <cstdio>
#include <algorithm>
#include <unordered_set>

namespace dvm {
using namespace dex;
struct Klass; struct Obj; struct VM;
struct Val{ u64 p=0; Obj* r=nullptr; };
inline Val I(s32 v){ Val x; x.p=(u32)v; return x; } inline Val J(s64 v){ Val x; x.p=(u64)v; return x; }
inline Val F(float v){ Val x; u32 b; memcpy(&b,&v,4); x.p=b; return x; } inline Val DV(double v){ Val x; memcpy(&x.p,&v,8); return x; }
inline Val Z(bool v){ return I(v?1:0); } inline Val R(Obj*o){ Val x; x.r=o; return x; }
inline s32 asI(const Val&v){ return (s32)(u32)v.p; } inline s64 asJ(const Val&v){ return (s64)v.p; }
inline float asF(const Val&v){ u32 b=(u32)v.p; float f; memcpy(&f,&b,4); return f; } inline double asD(const Val&v){ double d; memcpy(&d,&v.p,8); return d; }

struct Obj{ Klass* k=nullptr; std::vector<Val> f; std::map<std::string,Val>* extra=nullptr; virtual ~Obj(){} };
struct Str: Obj{ std::u16string s; };
struct Arr: Obj{ std::string type; std::vector<Val> v; };
struct Box: Obj{ Val v; };                                    // Integer, Long, Float, Double, Boolean, Character, Short, Byte
struct Throwable: Obj{ std::u16string msg; Obj* cause=nullptr; std::string trace; };
struct JThrow{ Obj* ex; };

struct Args{ std::vector<Val> v; Obj* o(int i)const{ return v[i].r; } s32 i(int k)const{ return asI(v[k]); } s64 l(int k)const{ return asJ(v[k]); } float f(int k)const{ return asF(v[k]); } double d(int k)const{ return asD(v[k]); } bool z(int k)const{ return asI(v[k])!=0; } size_t size()const{ return v.size(); } };
using Native=std::function<Val(VM&,Args&)>;

struct Method{ Klass* owner=nullptr; std::string name, desc, shorty; u32 flags=0; File* f=nullptr; u32 codeOff=0; bool codeReady=false; Code code; Native fn; bool isStatic()const{ return flags&0x0008; } };
struct Klass{ std::string name; Klass* super=nullptr; std::vector<Klass*> ifaces; File* f=nullptr; int def=-1; bool iface=false, linked=false; int init=0;
  std::unordered_map<std::string,Method*> methods; std::unordered_map<std::string,int> slots; int nslots=0; std::unordered_map<std::string,Val> statics; std::function<Obj*()> make; };

inline std::u16string U16(const std::string&s){ std::u16string o; for(size_t i=0;i<s.size();){ unsigned char c=s[i]; if(c<0x80){ o+=c; i++; } else if((c&0xe0)==0xc0&&i+1<s.size()){ o+=char16_t(((c&0x1f)<<6)|(s[i+1]&0x3f)); i+=2; } else if((c&0xf0)==0xe0&&i+2<s.size()){ o+=char16_t(((c&0x0f)<<12)|((s[i+1]&0x3f)<<6)|(s[i+2]&0x3f)); i+=3; } else if(i+3<s.size()){ u32 cp=((c&7)<<18)|((s[i+1]&0x3f)<<12)|((s[i+2]&0x3f)<<6)|(s[i+3]&0x3f); cp-=0x10000; o+=char16_t(0xD800+(cp>>10)); o+=char16_t(0xDC00+(cp&0x3ff)); i+=4; } else i++; } return o; }
inline std::string U8(const std::u16string&s){ std::string o; for(size_t i=0;i<s.size();i++){ u32 c=s[i]; if(c>=0xD800&&c<0xDC00&&i+1<s.size()){ c=0x10000+((c-0xD800)<<10)+(s[i+1]-0xDC00); i++; } if(c<0x80) o+=char(c); else if(c<0x800){ o+=char(0xc0|(c>>6)); o+=char(0x80|(c&63)); } else if(c<0x10000){ o+=char(0xe0|(c>>12)); o+=char(0x80|((c>>6)&63)); o+=char(0x80|(c&63)); } else { o+=char(0xf0|(c>>18)); o+=char(0x80|((c>>12)&63)); o+=char(0x80|((c>>6)&63)); o+=char(0x80|(c&63)); } } return o; }

// Java's Float/Double.toString (shortest text that reads back to the same value)
inline std::string jnum(double v,bool isFloat){ if(std::isnan(v)) return "NaN"; if(std::isinf(v)) return v>0?"Infinity":"-Infinity"; if(v==0) return std::signbit(v)?"-0.0":"0.0";
  char b[64]; int prec=1; for(;prec<=17;prec++){ snprintf(b,64,"%.*e",prec-1,v); if(isFloat?(float)strtod(b,0)==(float)v:strtod(b,0)==v) break; }
  std::string m(b); size_t e=m.find('e'); std::string mant=m.substr(0,e); int ex=atoi(m.c_str()+e+1); bool neg=mant[0]=='-'; if(neg) mant=mant.substr(1); std::string dig; for(char c:mant) if(isdigit((unsigned char)c)) dig+=c; while(dig.size()>1&&dig.back()=='0') dig.pop_back();
  std::string out; double a=fabs(v); if(a>=1e-3&&a<1e7){ if(ex>=0){ std::string ip=dig.substr(0,std::min<size_t>(dig.size(),ex+1)); while((int)ip.size()<ex+1) ip+='0'; std::string fp=(int)dig.size()>ex+1?dig.substr(ex+1):"0"; out=ip+"."+fp; } else { out="0."+std::string(-ex-1,'0')+dig; } }
  else { out=dig.substr(0,1)+"."+(dig.size()>1?dig.substr(1):"0")+"E"+std::to_string(ex); } return (neg?"-":"")+out; }

struct VM {
  std::vector<std::unique_ptr<File>> files; std::unordered_map<std::string,Klass*> classes; std::unordered_map<std::string,Native> natives, overrides; std::unordered_map<std::string,std::function<Val()>> nstatics;
  std::unordered_map<std::string,std::string> nsuper; std::unordered_map<std::string,std::function<Obj*()>> nmake; std::unordered_map<std::string,std::vector<std::string>> nifaces;
  std::map<std::pair<File*,u32>,Str*> interned; std::unordered_set<std::string> warned; Val ret; long long budget=0; std::function<void(const std::string&)> log=[](const std::string&s){ printf("[menu] %s\n",s.c_str()); };
  void warn(const std::string&s){ if(warned.insert(s).second) log(s); }
  bool addDex(std::vector<u8> d){ auto f=std::make_unique<File>(); if(!f->load(std::move(d))) return false; files.push_back(std::move(f)); return true; }

  // ---------- classes ----------
  Klass* find(const std::string&name){ auto it=classes.find(name); if(it!=classes.end()) return it->second; Klass* k=new Klass; k->name=name; classes[name]=k;
    for(auto&f:files){ auto ci=f->classIndex.find(name); if(ci!=f->classIndex.end()){ k->f=f.get(); k->def=ci->second; break; } }
    if(k->f){ ClassDef&c=k->f->cls(k->def); k->iface=c.flags&0x200; if(c.super!=0xffffffff) k->super=find(k->f->types[c.super]); for(auto&i:k->f->interfaces(c)) k->ifaces.push_back(find(i));
      k->nslots=k->super?k->super->nslots:0; for(auto&fd:c.ifields){ auto&fi=k->f->fields[fd.idx]; k->slots[fi.name+":"+fi.type]=k->nslots++; }
      auto add=[&](const MethodDef&md){ auto&mi=k->f->methods[md.idx]; Method* m=new Method; m->owner=k; m->name=mi.name; m->desc=k->f->protos[mi.proto].desc; m->shorty=k->f->protos[mi.proto].shorty; m->flags=md.flags; m->f=k->f; m->codeOff=md.codeOff;
        auto o=overrides.find(name+"->"+m->name+m->desc); if(o!=overrides.end()) m->fn=o->second; else if(md.flags&0x0100){ auto n=natives.find(name+"->"+m->name+m->desc); if(n!=natives.end()) m->fn=n->second; }
        k->methods[m->name+m->desc]=m; };
      for(auto&md:c.direct) add(md); for(auto&md:c.virt) add(md); }
    else { if(name[0]=='['){ k->super=find("Ljava/lang/Object;"); } else if(name!="Ljava/lang/Object;"){ auto s=nsuper.find(name); k->super=find(s!=nsuper.end()?s->second:"Ljava/lang/Object;"); } auto ii=nifaces.find(name); if(ii!=nifaces.end()) for(auto&i:ii->second) k->ifaces.push_back(find(i)); auto mk=nmake.find(name); if(mk!=nmake.end()) k->make=mk->second; k->nslots=0; }
    return k; }
  bool isA(Klass* k,const std::string&name){ for(Klass* c=k;c;c=c->super){ if(c->name==name) return true; for(Klass* i:c->ifaces) if(isA(i,name)) return true; } return false; }
  bool isA(Obj* o,const std::string&name){ return o&&isA(o->k,name); }
  Obj* alloc(Klass* k){ Klass* n=k; while(n&&n->f) n=n->super; Obj* o=nullptr; for(Klass* c=n;c&&!o;c=c->super) if(c->make) o=c->make(); if(!o) o=new Obj; o->k=k; o->f.resize(k->nslots); return o; }
  Obj* newObj(const std::string&cls){ Klass*k=find(cls); initClass(k); return alloc(k); }
  void initClass(Klass* k){ if(k->init) return; k->init=1; if(k->super) initClass(k->super); if(k->f){ ClassDef&c=k->f->cls(k->def);
      std::vector<EncVal> vals; if(c.statics){ const u8*p=k->f->b+c.statics; u32 n=uleb(p); for(u32 i=0;i<n;i++) vals.push_back(readEnc(p)); }
      for(size_t i=0;i<c.sfields.size();i++){ auto&fi=k->f->fields[c.sfields[i].idx]; Val v; if(i<vals.size()) v=encToVal(k->f,vals[i]); k->statics[fi.name]=v; }
      auto it=k->methods.find("<clinit>()V"); if(it!=k->methods.end()){ Args a; try{ invoke(it->second,a); } catch(JThrow&t){ log("class set-up failed: "+k->name+" "+describe(t.ex)); } } } k->init=2; }
  Val encToVal(File* f,const EncVal&e){ switch(e.type){ case 0x17: return R(str(f,e.idx)); case 0x1e: return Val(); case 0x1f: return I((s32)e.bits); case 0x10: case 0x11: case 0x06:{ Val v; v.p=e.bits; return v; } default:{ Val v; v.p=e.bits; if(e.type<=0x04) v.p=(u32)(s32)(s64)e.bits; return v; } } }

  // ---------- strings, arrays, exceptions ----------
  Str* str(const std::u16string&s){ static Klass* k=nullptr; if(!k) k=find("Ljava/lang/String;"); Str* o=new Str; o->k=k; o->s=s; return o; }
  Str* str(const std::string&s){ return str(U16(s)); }
  Str* str(File* f,u32 idx){ auto key=std::make_pair(f,idx); auto it=interned.find(key); if(it!=interned.end()) return it->second; return interned[key]=str(f->str16(idx)); }
  Arr* arr(const std::string&type,size_t n){ Arr* a=new Arr; a->k=find(type); a->type=type; a->v.resize(n); return a; }
  Obj* exc(const std::string&cls,const std::string&msg=""){ Klass*k=find(cls); Throwable* t=new Throwable; t->k=k; t->msg=U16(msg); t->f.resize(k->nslots); return t; }
  [[noreturn]] void raise(const std::string&cls,const std::string&msg=""){ throw JThrow{exc(cls,msg)}; }
  std::string describe(Obj* e){ if(!e) return "null"; std::string s=e->k->name; if(auto t=dynamic_cast<Throwable*>(e)) { if(!t->msg.empty()) s+=": "+U8(t->msg); if(!t->trace.empty()) s+=" (at"+t->trace+")"; } return s; }
  std::u16string toStr(Obj* o){ if(!o) return u"null"; if(auto s=dynamic_cast<Str*>(o)) return s->s; Val r=callVirtual(o,"toString","()Ljava/lang/String;",{}); return r.r?((Str*)r.r)->s:u"null"; }
  std::u16string valStr(const Val&v,char t){ switch(t){ case 'I': case 'S': case 'B': return U16(std::to_string(asI(v))); case 'J': return U16(std::to_string(asJ(v))); case 'F': return U16(jnum(asF(v),true)); case 'D': return U16(jnum(asD(v),false)); case 'Z': return asI(v)?u"true":u"false"; case 'C': return std::u16string(1,(char16_t)asI(v)); default: return toStr(v.r); } }

  // ---------- fields ----------
  int slot(Klass* k,const std::string&key){ for(Klass* c=k;c;c=c->super){ auto it=c->slots.find(key); if(it!=c->slots.end()) return it->second; } return -1; }
  Val& sfield(const std::string&cls,const std::string&name){ for(Klass* c=find(cls);c;c=c->super){ initClass(c); auto it=c->statics.find(name); if(it!=c->statics.end()) return it->second; if(!c->f){ auto ns=nstatics.find(c->name+"->"+name); if(ns!=nstatics.end()){ c->statics[name]=ns->second(); return c->statics[name]; } } }
    Klass* k=find(cls); if(!k->f){ Obj* o=alloc(k); o->extra=new std::map<std::string,Val>; (*o->extra)["name"]=R(str(name)); (*o->extra)["ordinal"]=I((s32)k->statics.size()); return k->statics[name]=R(o); } warn("unknown static "+cls+"."+name); return k->statics[name]; }
  Val& ifield(Obj* o,const std::string&name,const std::string&type){ if(!o) raise("Ljava/lang/NullPointerException;","field "+name); int s=slot(o->k,name+":"+type); if(s<0||s>=(int)o->f.size()){ if(!o->extra) o->extra=new std::map<std::string,Val>; return (*o->extra)[name]; } return o->f[s]; }

  // ---------- calls ----------
  Method* lookup(Klass* k,const std::string&key){ for(Klass* c=k;c;c=c->super){ auto it=c->methods.find(key); if(it!=c->methods.end()) return it->second; if(!c->f){ auto n=natives.find(c->name+"->"+key); if(n!=natives.end()){ Method* m=new Method; m->owner=c; m->fn=n->second; size_t p=key.find('('); m->name=key.substr(0,p); m->desc=key.substr(p); c->methods[key]=m; return m; } } }
    for(Klass* c=k;c;c=c->super) for(Klass* i:c->ifaces){ Method* m=lookup(i,key); if(m&&(m->fn||(m->codeOff&&!(m->flags&0x400)))) return m; } return nullptr; }
  Val invoke(Method* m,Args& a){ if(m->fn){ ret=m->fn(*this,a); return ret; } if(!m->codeOff){ raise("Ljava/lang/AbstractMethodError;",m->owner->name+"->"+m->name+m->desc); } return run(m,a); }
  Val callVirtual(Obj* o,const std::string&name,const std::string&desc,std::vector<Val> rest){ if(!o) raise("Ljava/lang/NullPointerException;",name); Method* m=lookup(o->k,name+desc); if(!m){ if(name=="toString"&&desc=="()Ljava/lang/String;") return R(str(o->k->name.substr(1,o->k->name.size()-2)+"@obj")); if(name=="hashCode") return I((s32)(intptr_t)o); if(name=="equals") return Z(o==rest[0].r); raise("Ljava/lang/UnsupportedOperationException;","missing "+o->k->name+"->"+name+desc); }
    Args a; a.v.push_back(R(o)); for(auto&v:rest) a.v.push_back(v); return invoke(m,a); }
  Val callStatic(const std::string&cls,const std::string&name,const std::string&desc,std::vector<Val> args){ Klass*k=find(cls); initClass(k); Method* m=lookup(k,name+desc); if(!m) raise("Ljava/lang/NoSuchMethodError;",cls+"->"+name+desc); Args a; a.v=std::move(args); return invoke(m,a); }
  Obj* construct(const std::string&cls,const std::string&desc,std::vector<Val> args){ Klass*k=find(cls); initClass(k); Obj* o=alloc(k); Method* m=lookup(k,"<init>"+desc); if(m){ Args a; a.v.push_back(R(o)); for(auto&v:args) a.v.push_back(v); invoke(m,a); } return o; }
  bool eq(Obj* a,Obj* b){ if(a==b) return true; if(!a||!b) return false; if(auto x=dynamic_cast<Str*>(a)){ auto y=dynamic_cast<Str*>(b); return y&&x->s==y->s; } if(auto x=dynamic_cast<Box*>(a)){ auto y=dynamic_cast<Box*>(b); return y&&x->k==y->k&&x->v.p==y->v.p; } if(a->k->f){ Method* m=lookup(a->k,"equals(Ljava/lang/Object;)Z"); if(m&&!m->fn){ Args q; q.v={R(a),R(b)}; return asI(invoke(m,q)); } } return false; }
  s32 hash(Obj* a){ if(!a) return 0; if(auto x=dynamic_cast<Str*>(a)){ s32 h=0; for(char16_t c:x->s) h=31*h+c; return h; } if(auto x=dynamic_cast<Box*>(a)) return (s32)(x->v.p^(x->v.p>>32)); return (s32)(intptr_t)a; }

  Val run(Method* m,Args& a);
  // what a call or field in the menu's code leads to never changes, so it is looked up by name only the first time
  struct Site{ std::string key; Klass* cls=nullptr; Klass* forK=nullptr; Method* to=nullptr; Method* direct=nullptr; Klass* slotK=nullptr; int slot=-1; Val* st=nullptr; };
  std::unordered_map<File*,std::pair<std::vector<Site>,std::vector<Site>>> sites; // methods, fields
  std::pair<std::vector<Site>,std::vector<Site>>& sitesOf(File* f){ auto& s=sites[f]; if(s.first.empty()){ s.first.resize(f->methods.size()+1); s.second.resize(f->fields.size()+1); } return s; }
  Val& fieldAt(Obj* o,File* f,std::vector<Site>& t,u32 i){ Site& s=t[i]; if(o&&s.slotK==o->k&&s.slot<(int)o->f.size()) return o->f[s.slot]; auto&fi=f->fields[i]; if(o){ int n=slot(o->k,fi.name+":"+fi.type); if(n>=0&&n<(int)o->f.size()){ s.slotK=o->k; s.slot=n; } } return ifield(o,fi.name,fi.type); }
  Val& staticAt(File* f,std::vector<Site>& t,u32 i){ Site& s=t[i]; if(s.st) return *s.st; auto&fi=f->fields[i]; Val& v=sfield(fi.cls,fi.name); if(find(fi.cls)->init==2) s.st=&v; return v; }
};

// ---------------- the interpreter ----------------
inline Val VM::run(Method* m,Args& a){
  if(!m->codeReady){ m->code=m->f->code(m->codeOff); m->codeReady=true; }
  const Code& c=m->code; File* f=m->f; std::vector<Val> r(c.regs);
  { int reg=c.regs-c.ins, ai=0; if(!m->isStatic()){ r[reg++]=a.v[ai++]; } for(size_t i=1;i<m->shorty.size();i++){ char t=m->shorty[i]; if(ai<(int)a.v.size()) r[reg]=a.v[ai]; ai++; reg+=(t=='J'||t=='D')?2:1; } }
  auto& known=sitesOf(f); auto& kCalls=known.first; auto& kFields=known.second; const u16* in=c.insns; u32 pc=0; Obj* pending=nullptr; Val res;
  auto A4=[&](u16 x){ return (x>>8)&0xf; }; auto B4=[&](u16 x){ return x>>12; };
  auto i32at=[&](u32 p){ return (s32)(in[p]|(u32(in[p+1])<<16)); };
  auto gatherArgs=[&](u16 ins,u32 p,bool range,Method* target,const std::string&shorty,bool hasThis,Args& out){ std::vector<u32> regs; if(range){ u32 n=ins>>8, first=in[p+2]; for(u32 k=0;k<n;k++) regs.push_back(first+k); } else { u32 n=ins>>12, g=(ins>>8)&0xf, w=in[p+2]; u32 all[5]={w&0xf,(w>>4)&0xf,(w>>8)&0xf,(w>>12)&0xf,g}; for(u32 k=0;k<n;k++) regs.push_back(all[k]); }
    size_t ri=0; if(hasThis){ out.v.push_back(r[regs[ri++]]); } for(size_t i=1;i<shorty.size()&&ri<regs.size();i++){ char t=shorty[i]; out.v.push_back(r[regs[ri]]); ri+=(t=='J'||t=='D')?2:1; } (void)target; };
  for(;;){
    try{
      for(;;){
        if(--budget<0){ budget=1<<30; raise("Ljava/lang/Error;","menu code ran too long"); }
        u16 ins=in[pc]; u8 op=ins&0xff; u32 AA=ins>>8;
        switch(op){
          case 0x00: pc+=1; break;
          case 0x01: case 0x04: case 0x07: r[A4(ins)]=r[B4(ins)]; pc+=1; break;
          case 0x02: case 0x05: case 0x08: r[AA]=r[in[pc+1]]; pc+=2; break;
          case 0x03: case 0x06: case 0x09: r[in[pc+1]]=r[in[pc+2]]; pc+=3; break;
          case 0x0a: case 0x0b: case 0x0c: r[AA]=res; pc+=1; break;
          case 0x0d: r[AA]=R(pending); pc+=1; break;
          case 0x0e: return Val();
          case 0x0f: case 0x10: case 0x11: return r[AA];
          case 0x12:{ s32 v=(s32)(ins<<16)>>28; r[A4(ins)]=I(v); pc+=1; break; }
          case 0x13: r[AA]=I((s16)in[pc+1]); pc+=2; break;
          case 0x14: r[AA]=I(i32at(pc+1)); pc+=3; break;
          case 0x15: r[AA]=I((s32)(u32(in[pc+1])<<16)); pc+=2; break;
          case 0x16: r[AA]=J((s16)in[pc+1]); pc+=2; break;
          case 0x17: r[AA]=J(i32at(pc+1)); pc+=3; break;
          case 0x18:{ u64 v=0; for(int k=0;k<4;k++) v|=u64(in[pc+1+k])<<(16*k); Val x; x.p=v; r[AA]=x; pc+=5; break; }
          case 0x19: r[AA]=J((s64)(u64(in[pc+1])<<48)); pc+=2; break;
          case 0x1a: r[AA]=R(str(f,in[pc+1])); pc+=2; break;
          case 0x1b: r[AA]=R(str(f,(u32)i32at(pc+1))); pc+=3; break;
          case 0x1c:{ Obj* o=newObj("Ljava/lang/Class;"); auto*b=new std::map<std::string,Val>; (*b)["name"]=R(str(f->types[in[pc+1]])); o->extra=b; r[AA]=R(o); pc+=2; break; }
          case 0x1d: case 0x1e: pc+=1; break;
          case 0x1f: pc+=2; break;                              // check-cast: lenient
          case 0x20:{ Obj* o=r[B4(ins)].r; r[A4(ins)]=Z(o&&isA(o,f->types[in[pc+1]])); pc+=2; break; }
          case 0x21:{ Arr* x=(Arr*)r[B4(ins)].r; if(!x) raise("Ljava/lang/NullPointerException;","array length"); r[A4(ins)]=I((s32)x->v.size()); pc+=1; break; }
          case 0x22:{ Klass* k=find(f->types[in[pc+1]]); initClass(k); r[AA]=R(alloc(k)); pc+=2; break; }
          case 0x23:{ s32 n=asI(r[B4(ins)]); if(n<0) raise("Ljava/lang/NegativeArraySizeException;"); r[A4(ins)]=R(arr(f->types[in[pc+1]],n)); pc+=2; break; }
          case 0x24: case 0x25:{ std::string t=f->types[in[pc+1]]; std::vector<u32> regs; if(op==0x25){ for(u32 k=0;k<AA;k++) regs.push_back(in[pc+2]+k); } else { u32 n=ins>>12,g=(ins>>8)&0xf,w=in[pc+2]; u32 all[5]={w&0xf,(w>>4)&0xf,(w>>8)&0xf,(w>>12)&0xf,g}; for(u32 k=0;k<n;k++) regs.push_back(all[k]); }
            Arr* x=arr(t,regs.size()); for(size_t k=0;k<regs.size();k++) x->v[k]=r[regs[k]]; res=R(x); pc+=3; break; }
          case 0x26:{ Arr* x=(Arr*)r[AA].r; const u16* pl=in+pc+i32at(pc+1); u16 w=pl[1]; u32 n=pl[2]|(u32(pl[3])<<16); const u8* d=(const u8*)(pl+4); if(!x) raise("Ljava/lang/NullPointerException;");
            for(u32 k=0;k<n&&k<x->v.size();k++){ u64 v=0; memcpy(&v,d+k*w,w); if(w<8&&x->type!="[F"&&x->type!="[C"){ int sh=64-8*w; v=(u64)(((s64)(v<<sh))>>sh); if(w<=4) v=(u32)v; } x->v[k].p=v; } pc+=3; break; }
          case 0x27:{ Obj* e=r[AA].r; if(!e) e=exc("Ljava/lang/NullPointerException;","throw null"); throw JThrow{e}; }
          case 0x28: pc+=(s8)AA; break;
          case 0x29: pc+=(s16)in[pc+1]; break;
          case 0x2a: pc+=i32at(pc+1); break;
          case 0x2b:{ const u16* pl=in+pc+i32at(pc+1); u16 n=pl[1]; s32 first=(s32)(pl[2]|(u32(pl[3])<<16)); s32 v=asI(r[AA]); s32 idx=v-first; if(idx>=0&&idx<n){ const u16* t=pl+4+2*idx; pc+=(s32)(t[0]|(u32(t[1])<<16)); } else pc+=3; break; }
          case 0x2c:{ const u16* pl=in+pc+i32at(pc+1); u16 n=pl[1]; s32 v=asI(r[AA]); bool hit=false; for(u16 k=0;k<n;k++){ s32 key=(s32)(pl[2+2*k]|(u32(pl[3+2*k])<<16)); if(key==v){ const u16* t=pl+2+2*n+2*k; pc+=(s32)(t[0]|(u32(t[1])<<16)); hit=true; break; } } if(!hit) pc+=3; break; }
          case 0x2d: case 0x2e:{ float x=asF(r[in[pc+1]&0xff]), y=asF(r[in[pc+1]>>8]); r[AA]=I(x>y?1:x==y?0:x<y?-1:(op==0x2e?1:-1)); pc+=2; break; }
          case 0x2f: case 0x30:{ double x=asD(r[in[pc+1]&0xff]), y=asD(r[in[pc+1]>>8]); r[AA]=I(x>y?1:x==y?0:x<y?-1:(op==0x30?1:-1)); pc+=2; break; }
          case 0x31:{ s64 x=asJ(r[in[pc+1]&0xff]), y=asJ(r[in[pc+1]>>8]); r[AA]=I(x>y?1:x==y?0:-1); pc+=2; break; }
          case 0x32: case 0x33: case 0x34: case 0x35: case 0x36: case 0x37:{ const Val&x=r[A4(ins)],&y=r[B4(ins)]; bool t; if(op<=0x33){ bool e=(x.r||y.r)?x.r==y.r:asI(x)==asI(y); t=op==0x32?e:!e; } else { s32 p=asI(x),q=asI(y); t=op==0x34?p<q:op==0x35?p>=q:op==0x36?p>q:p<=q; } pc+=t?(s16)in[pc+1]:2; break; }
          case 0x38: case 0x39: case 0x3a: case 0x3b: case 0x3c: case 0x3d:{ const Val&x=r[AA]; bool t; if(op<=0x39){ bool z=!x.r&&asI(x)==0; t=op==0x38?z:!z; } else { s32 p=asI(x); t=op==0x3a?p<0:op==0x3b?p>=0:op==0x3c?p>0:p<=0; } pc+=t?(s16)in[pc+1]:2; break; }
          case 0x44: case 0x45: case 0x46: case 0x47: case 0x48: case 0x49: case 0x4a:{ Arr* x=(Arr*)r[in[pc+1]&0xff].r; s32 i=asI(r[in[pc+1]>>8]); if(!x) raise("Ljava/lang/NullPointerException;","array"); if(i<0||i>=(s32)x->v.size()) raise("Ljava/lang/ArrayIndexOutOfBoundsException;",std::to_string(i)); r[AA]=x->v[i]; pc+=2; break; }
          case 0x4b: case 0x4c: case 0x4d: case 0x4e: case 0x4f: case 0x50: case 0x51:{ Arr* x=(Arr*)r[in[pc+1]&0xff].r; s32 i=asI(r[in[pc+1]>>8]); if(!x) raise("Ljava/lang/NullPointerException;","array"); if(i<0||i>=(s32)x->v.size()) raise("Ljava/lang/ArrayIndexOutOfBoundsException;",std::to_string(i)); Val v=r[AA];
            if(op==0x4e) v.p=(u32)(asI(v)&1); else if(op==0x4f) v.p=(u32)(s32)(s8)asI(v); else if(op==0x50) v.p=(u32)(u16)asI(v); else if(op==0x51) v.p=(u32)(s32)(s16)asI(v); x->v[i]=v; pc+=2; break; }
          case 0x52: case 0x53: case 0x54: case 0x55: case 0x56: case 0x57: case 0x58:r[A4(ins)]=fieldAt(r[B4(ins)].r,f,kFields,in[pc+1]); pc+=2; break;
          case 0x59: case 0x5a: case 0x5b: case 0x5c: case 0x5d: case 0x5e: case 0x5f:fieldAt(r[B4(ins)].r,f,kFields,in[pc+1])=r[A4(ins)]; pc+=2; break;
          case 0x60: case 0x61: case 0x62: case 0x63: case 0x64: case 0x65: case 0x66:r[AA]=staticAt(f,kFields,in[pc+1]); pc+=2; break;
          case 0x67: case 0x68: case 0x69: case 0x6a: case 0x6b: case 0x6c: case 0x6d:staticAt(f,kFields,in[pc+1])=r[AA]; pc+=2; break;
          case 0x6e: case 0x6f: case 0x70: case 0x71: case 0x72: case 0x74: case 0x75: case 0x76: case 0x77: case 0x78:{
            bool range=op>=0x74; u8 kind=range?op-0x74+0x6e:op; auto&mi=f->methods[in[pc+1]]; const Proto&pr=f->protos[mi.proto]; Site& at=kCalls[in[pc+1]]; if(at.key.empty()){ at.key=mi.name+pr.desc; at.cls=find(mi.cls); } const std::string& key=at.key; Args args; gatherArgs(ins,pc,range,nullptr,pr.shorty,kind!=0x71,args);
            Method* target=nullptr;
            if(kind==0x71||kind==0x70||kind==0x6f){ if(kind==0x71) initClass(at.cls); if(!at.direct) at.direct=lookup(at.cls,key); target=at.direct; }
            else { Obj* self=args.v[0].r; if(!self) raise("Ljava/lang/NullPointerException;","calling "+mi.cls+"->"+mi.name); if(at.forK==self->k) target=at.to; else { target=lookup(self->k,key); if(!target) target=lookup(at.cls,key); if(target){ at.forK=self->k; at.to=target; } } }
            if(!target){ if(kind!=0x71&&args.v[0].r&&(mi.name=="toString"||mi.name=="hashCode"||mi.name=="equals")){ Obj*o=args.v[0].r; res=mi.name=="toString"?R(str(toStr(o)==u"null"?u"obj":toStr(o))):mi.name=="hashCode"?I(hash(o)):Z(eq(o,args.v[1].r)); pc+=3; break; }
              if(mi.name=="<init>"){ res=Val(); pc+=3; break; }
              Klass* nk=find(mi.cls); while(nk&&nk->f) nk=nk->super; if(nk&&nk->name!="Ljava/lang/Object;"){ warn("not available on PC (skipped): "+mi.cls+"->"+key); res=Val(); pc+=3; break; }
              raise("Ljava/lang/UnsupportedOperationException;","not available on PC: "+mi.cls+"->"+key); }
            res=invoke(target,args); pc+=3; break; }
          case 0x7b: r[A4(ins)]=I(-asI(r[B4(ins)])); pc+=1; break;
          case 0x7c: r[A4(ins)]=I(~asI(r[B4(ins)])); pc+=1; break;
          case 0x7d: r[A4(ins)]=J(-asJ(r[B4(ins)])); pc+=1; break;
          case 0x7e: r[A4(ins)]=J(~asJ(r[B4(ins)])); pc+=1; break;
          case 0x7f: r[A4(ins)]=F(-asF(r[B4(ins)])); pc+=1; break;
          case 0x80: r[A4(ins)]=DV(-asD(r[B4(ins)])); pc+=1; break;
          case 0x81: r[A4(ins)]=J(asI(r[B4(ins)])); pc+=1; break;
          case 0x82: r[A4(ins)]=F((float)asI(r[B4(ins)])); pc+=1; break;
          case 0x83: r[A4(ins)]=DV((double)asI(r[B4(ins)])); pc+=1; break;
          case 0x84: r[A4(ins)]=I((s32)asJ(r[B4(ins)])); pc+=1; break;
          case 0x85: r[A4(ins)]=F((float)asJ(r[B4(ins)])); pc+=1; break;
          case 0x86: r[A4(ins)]=DV((double)asJ(r[B4(ins)])); pc+=1; break;
          case 0x87: case 0x8a:{ double v=op==0x87?asF(r[B4(ins)]):asD(r[B4(ins)]); s32 o=std::isnan(v)?0:v>=2147483647.0?INT32_MAX:v<=-2147483648.0?INT32_MIN:(s32)v; r[A4(ins)]=I(o); pc+=1; break; }
          case 0x88: case 0x8b:{ double v=op==0x88?asF(r[B4(ins)]):asD(r[B4(ins)]); s64 o=std::isnan(v)?0:v>=9.2233720368547758e18?INT64_MAX:v<=-9.2233720368547758e18?INT64_MIN:(s64)v; r[A4(ins)]=J(o); pc+=1; break; }
          case 0x89: r[A4(ins)]=DV((double)asF(r[B4(ins)])); pc+=1; break;
          case 0x8c: r[A4(ins)]=F((float)asD(r[B4(ins)])); pc+=1; break;
          case 0x8d: r[A4(ins)]=I((s8)asI(r[B4(ins)])); pc+=1; break;
          case 0x8e: r[A4(ins)]=I((u16)asI(r[B4(ins)])); pc+=1; break;
          case 0x8f: r[A4(ins)]=I((s16)asI(r[B4(ins)])); pc+=1; break;
          default:{
            if(op>=0x90&&op<=0xcf){ bool two=op>=0xb0; u8 base=two?op-0x20:op; u32 dst,x,y; if(two){ dst=A4(ins); x=dst; y=B4(ins); } else { dst=AA; x=in[pc+1]&0xff; y=in[pc+1]>>8; } int o=base-0x90;
              if(o<=0x0a){ s32 p=asI(r[x]),q=asI(r[y]),v=0; switch(o){ case 0: v=(s32)((u32)p+(u32)q); break; case 1: v=(s32)((u32)p-(u32)q); break; case 2: v=(s32)((u32)p*(u32)q); break; case 3: if(!q) raise("Ljava/lang/ArithmeticException;","/ by zero"); v=(p==INT32_MIN&&q==-1)?p:p/q; break; case 4: if(!q) raise("Ljava/lang/ArithmeticException;","/ by zero"); v=(q==-1)?0:p%q; break; case 5: v=p&q; break; case 6: v=p|q; break; case 7: v=p^q; break; case 8: v=(s32)((u32)p<<(q&31)); break; case 9: v=p>>(q&31); break; case 10: v=(s32)((u32)p>>(q&31)); break; } r[dst]=I(v); }
              else if(o<=0x15){ s64 p=asJ(r[x]),q=asJ(r[y]),v=0; switch(o-0x0b){ case 0: v=(s64)((u64)p+(u64)q); break; case 1: v=(s64)((u64)p-(u64)q); break; case 2: v=(s64)((u64)p*(u64)q); break; case 3: if(!q) raise("Ljava/lang/ArithmeticException;","/ by zero"); v=(p==INT64_MIN&&q==-1)?p:p/q; break; case 4: if(!q) raise("Ljava/lang/ArithmeticException;","/ by zero"); v=(q==-1)?0:p%q; break; case 5: v=p&q; break; case 6: v=p|q; break; case 7: v=p^q; break; case 8: v=(s64)((u64)p<<(asI(r[y])&63)); break; case 9: v=p>>(asI(r[y])&63); break; case 10: v=(s64)((u64)p>>(asI(r[y])&63)); break; } r[dst]=J(v); }
              else if(o<=0x1a){ float p=asF(r[x]),q=asF(r[y]),v=0; switch(o-0x16){ case 0: v=p+q; break; case 1: v=p-q; break; case 2: v=p*q; break; case 3: v=p/q; break; case 4: v=fmodf(p,q); break; } r[dst]=F(v); }
              else { double p=asD(r[x]),q=asD(r[y]),v=0; switch(o-0x1b){ case 0: v=p+q; break; case 1: v=p-q; break; case 2: v=p*q; break; case 3: v=p/q; break; case 4: v=fmod(p,q); break; } r[dst]=DV(v); }
              pc+=two?1:2; break; }
            if(op>=0xd0&&op<=0xe2){ bool l16=op<=0xd7; u32 dst,x; s32 lit; int o; if(l16){ dst=A4(ins); x=B4(ins); lit=(s16)in[pc+1]; o=op-0xd0; } else { dst=AA; x=in[pc+1]&0xff; lit=(s8)(in[pc+1]>>8); o=op-0xd8; } s32 p=asI(r[x]),v=0;
              switch(o){ case 0: v=(s32)((u32)p+(u32)lit); break; case 1: v=(s32)((u32)lit-(u32)p); break; case 2: v=(s32)((u32)p*(u32)lit); break; case 3: if(!lit) raise("Ljava/lang/ArithmeticException;","/ by zero"); v=(p==INT32_MIN&&lit==-1)?p:p/lit; break; case 4: if(!lit) raise("Ljava/lang/ArithmeticException;","/ by zero"); v=lit==-1?0:p%lit; break; case 5: v=p&lit; break; case 6: v=p|lit; break; case 7: v=p^lit; break; case 8: v=(s32)((u32)p<<(lit&31)); break; case 9: v=p>>(lit&31); break; case 10: v=(s32)((u32)p>>(lit&31)); break; }
              r[dst]=I(v); pc+=2; break; }
            raise("Ljava/lang/VerifyError;","opcode "+std::to_string(op)+" in "+m->owner->name+"->"+m->name); }
        }
      }
    } catch(JThrow& t){
      bool handled=false; for(auto&tr:c.tries){ if(pc<tr.start||pc>=tr.start+tr.count) continue; const u8* p=c.handlers+tr.handler; s32 n=sleb(p); for(s32 k=0;k<std::abs(n);k++){ u32 ti=uleb(p), addr=uleb(p); if(!handled&&isA(t.ex,f->types[ti])){ pc=addr; handled=true; } } if(!handled&&n<=0){ pc=uleb(p); handled=true; } break; }
      if(!handled){ if(auto th=dynamic_cast<Throwable*>(t.ex)) if(th->trace.size()<700){ std::string n=m->owner->name; size_t q=n.find_last_of('/'); th->trace+=" "+n.substr(q==std::string::npos?0:q+1)+"->"+m->name+"@"+std::to_string(pc); } throw; } pending=t.ex; }
  }
}
}
#pragma pop_macro("D")
#pragma pop_macro("N")
