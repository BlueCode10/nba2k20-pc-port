#pragma once
#pragma push_macro("N")
#pragma push_macro("D")
#undef N
#undef D
// The parts of the 12 SB menu that use the pages inside its own add-on package (Archive Manager, Scoreboard), files, floating windows, timers and phone information.
#include "droidui.h"
#include <regex>


namespace droidplug {
using namespace droidui;
inline std::wstring saves;                                     // folder that stands for the game's own files folder
inline std::function<float()> fpsNow;

// ---------------- the add-on package (an APK inside the APK) ----------------
struct Pack{ std::vector<u8> z; struct E{ int method; u32 csize,size,off; }; std::map<std::string,E> m;
  bool open(std::vector<u8> d){ z=std::move(d); m.clear(); if(z.size()<22) return false; size_t i=z.size()-22; for(;;i--){ if(*(u32*)&z[i]==0x06054b50) break; if(!i||z.size()-i>66000) return false; } u32 cs=*(u32*)&z[i+12],co=*(u32*)&z[i+16]; if((u64)co+cs>z.size()) return false;
    for(size_t q=co;q+46<=(size_t)co+cs&&*(u32*)&z[q]==0x02014b50;){ size_t nl=*(u16*)&z[q+28]; if(q+46+nl>z.size()) break; m[std::string((char*)&z[q+46],nl)]={*(u16*)&z[q+10],*(u32*)&z[q+20],*(u32*)&z[q+24],*(u32*)&z[q+42]}; q+=46+nl+*(u16*)&z[q+30]+*(u16*)&z[q+32]; } return !m.empty(); }
  bool read(const E&e,std::vector<u8>&o)const{ o.clear(); if((u64)e.off+30>z.size()||*(u32*)&z[e.off]!=0x04034b50||e.size>(256u<<20)) return false; u64 at=(u64)e.off+30+*(u16*)&z[e.off+26]+*(u16*)&z[e.off+28]; if(at+e.csize>z.size()) return false; std::vector<u8> c(z.begin()+at,z.begin()+at+e.csize); if(e.method==0){ o=std::move(c); return true; } return e.method==8&&Inflate(c,o,e.size).run(); }
  bool read(const std::string&n,std::vector<u8>&o)const{ auto i=m.find(n); return i!=m.end()&&read(i->second,o); } };
inline Pack pack; inline int packState=0;                       // 0 not looked at yet, 1 ready, -1 not usable
struct ResV{ int type=0; u32 v=0; std::string s; int sdk=-1; };
inline std::map<u32,ResV> resv; inline std::map<std::string,u32> resid;   // "layout/item_file" -> id
inline std::vector<std::string> strPool(const std::vector<u8>&d,size_t o){ std::vector<std::string> r; if(o+28>d.size()) return r; u32 n=*(u32*)&d[o+8],fl=*(u32*)&d[o+16],st=*(u32*)&d[o+20]; u16 h=*(u16*)&d[o+2];
  for(u32 i=0;i<n&&o+h+4*i+4<=d.size();i++){ size_t p=o+st+*(u32*)&d[o+h+4*i]; std::string s; auto have=[&](size_t k){ return p+k<=d.size(); }; if(fl&256){ if(!have(4)) break; p+=d[p]&128?2:1; u32 b=d[p++]; if(b&128) b=(b&127)<<8|d[p++]; if(have(b)) s.assign((char*)&d[p],b); } else { if(!have(2)) break; u32 b=*(u16*)&d[p]; p+=2; if(have(b*2)) s=U8(std::u16string((char16_t*)&d[p],b)); } r.push_back(s); } return r; }
inline void readTable(const std::vector<u8>&d){ size_t o=12; std::vector<std::string> gs; while(o+8<=d.size()){ u16 t=*(u16*)&d[o],h=*(u16*)&d[o+2]; u32 sz=*(u32*)&d[o+4]; if(sz<8||o+sz>d.size()) break; if(t==1) gs=strPool(d,o);
    if(t==0x200){ u32 pid=*(u32*)&d[o+8]; auto T=strPool(d,o+*(u32*)&d[o+268]), K=strPool(d,o+*(u32*)&d[o+276]); size_t q=o+h; while(q+8<=o+sz){ u16 t2=*(u16*)&d[q],h2=*(u16*)&d[q+2]; u32 s2=*(u32*)&d[q+4]; if(s2<8||q+s2>o+sz) break;
        if(t2==0x201){ u32 tid=d[q+8],n=*(u32*)&d[q+12],es=*(u32*)&d[q+16]; int sdk=*(u32*)&d[q+20]>=28?*(u16*)&d[q+20+24]:0; for(u32 i=0;i<n;i++){ u32 e=*(u32*)&d[q+h2+4*i]; if(e==0xffffffff||es+e+16>s2) continue; size_t p=q+es+e; if(*(u16*)&d[p+2]&1) continue; u32 k=*(u32*)&d[p+4]; size_t vp=p+*(u16*)&d[p]; ResV v; v.type=d[vp+3]; v.v=*(u32*)&d[vp+4]; v.sdk=sdk; if(v.type==3&&v.v<gs.size()) v.s=gs[v.v]; u32 id=pid<<24|tid<<16|i; auto it=resv.find(id); if(it==resv.end()||it->second.sdk<sdk) resv[id]=v; if(tid&&tid<=T.size()&&k<K.size()) resid[T[tid-1]+"/"+K[k]]=id; } }
        q+=s2; } }
    o+=sz; } }
inline bool ready(const std::string& name="\xE5\x90\xAF\xE5\x8A\xA8\xE5\x99\xA8_1.0.apk"){ if(packState) return packState>0; packState=-1; std::vector<u8> d,t; if(!dhost.asset||!dhost.asset("assets/"+name,d)||!pack.open(std::move(d))||!pack.read("resources.arsc",t)) return false; readTable(t); if(resid.count("layout/item_file")) packState=1; return packState>0; }

// ---------------- binary XML ----------------
struct Attr{ std::string name; int type=0; u32 v=0; std::string s; };
struct Node{ std::string name; std::vector<Attr> a; std::vector<std::unique_ptr<Node>> kids; const Attr* get(const char*n)const{ for(auto&x:a) if(x.name==n) return &x; return nullptr; } };
inline std::unique_ptr<Node> xml(const std::string&file){ std::vector<u8> d; if(!pack.read(file,d)||d.size()<16) return nullptr; std::vector<std::string> S; std::unique_ptr<Node> root; std::vector<Node*> st; size_t o=8;
  while(o+8<=d.size()){ u16 t=*(u16*)&d[o]; u32 sz=*(u32*)&d[o+4]; if(sz<8||o+sz>d.size()) break; if(t==1) S=strPool(d,o); else if(t==0x102&&sz>=36){ auto n=std::make_unique<Node>(); auto str=[&](u32 i){ return i<S.size()?S[i]:std::string(); }; n->name=str(*(u32*)&d[o+20]); u32 a0=*(u16*)&d[o+24],az=*(u16*)&d[o+26],cnt=*(u16*)&d[o+28];
      for(u32 i=0;i<cnt&&o+16+a0+i*az+20<=o+sz;i++){ size_t q=o+16+a0+i*az; Attr x; x.name=str(*(u32*)&d[q+4]); x.type=d[q+15]; x.v=*(u32*)&d[q+16]; if(x.type==3) x.s=str(x.v); n->a.push_back(x); }
      Node* p=n.get(); if(st.empty()){ if(!root) root=std::move(n); } else st.back()->kids.push_back(std::move(n)); st.push_back(p); } else if(t==0x103&&!st.empty()) st.pop_back(); o+=sz; } return root; }
inline ResV res(u32 id){ for(int i=0;i<8;i++){ auto it=resv.find(id); if(it==resv.end()) return {}; if(it->second.type!=1) return it->second; id=it->second.v; } return {}; }
inline float dimen(u32 v){ static const float div[4]={1.f/256,1.f/32768,1.f/8388608,1.f/2147483648.f}; float x=(float)(s32)(v&0xffffff00)*div[(v>>4)&3]; int u=v&15; return u==1||u==2?x*dhost.density:u==3?x*dhost.density*160/72:x; }
inline float num(const Attr*a,float d=0){ if(!a) return d; int t=a->type; u32 v=a->v; if(t==1){ ResV r=res(v); t=r.type; v=r.v; } if(t==5) return dimen(v); if(t==4){ float f; memcpy(&f,&v,4); return f; } if(t>=0x10) return (float)(s32)v; return d; }
inline int inum(const Attr*a,int d=0){ return a&&a->type>=0x10?(int)a->v:d; }
inline bool sysColor(u32 id,u32&c){ switch(id){ case 0x106000b: c=0xFFFFFFFF; return true; case 0x106000c: c=0xFF000000; return true; case 0x106000d: case 0x1060000: c=0; return true; } return false; }
inline bool color(const Attr*a,u32&c){ if(!a) return false; if(a->type>=0x1c&&a->type<=0x1f){ c=a->v; return true; } if(a->type==1){ if(sysColor(a->v,c)) return true; ResV r=res(a->v); if(r.type>=0x1c&&r.type<=0x1f){ c=r.v; return true; } } return false; }
inline int stateBits(const Node&n){ int m=0; for(auto&x:n.a){ if(x.name=="state_selected"&&x.v) m|=1; if(x.name=="state_pressed"&&x.v) m|=2; } return m; }
inline Drawable* mk(VM&vm,const char*c){ return (Drawable*)vm.newObj(c); }
inline Drawable* drawableById(VM&vm,u32 id);
inline Drawable* fromAttr(VM&vm,const Attr*a){ u32 c; if(color(a,c)){ Drawable* d=mk(vm,"Landroid/graphics/drawable/ColorDrawable;"); d->type=1; d->color=c; d->hasColor=true; return d; } return a&&a->type==1?drawableById(vm,a->v):nullptr; }
inline Drawable* build(VM&vm,const Node&n){
  if(n.name=="shape"){ Drawable* d=mk(vm,"Landroid/graphics/drawable/GradientDrawable;"); d->shape=inum(n.get("shape")); for(auto&kp:n.kids){ const Node&k=*kp; if(k.name=="solid"){ d->hasColor=color(k.get("color"),d->color); }
      else if(k.name=="corners"){ d->radius=num(k.get("radius")); if(k.get("topLeftRadius")||k.get("topRightRadius")||k.get("bottomLeftRadius")||k.get("bottomRightRadius")){ float tl=num(k.get("topLeftRadius"),d->radius),tr=num(k.get("topRightRadius"),d->radius),br=num(k.get("bottomRightRadius"),d->radius),bl=num(k.get("bottomLeftRadius"),d->radius); d->radii={tl,tl,tr,tr,br,br,bl,bl}; } }
      else if(k.name=="gradient"){ u32 c; for(auto w:{"startColor","centerColor","endColor"}) if(color(k.get(w),c)) d->colors.push_back(c); static const int o[8]={6,5,4,3,2,1,0,7}; d->orient=k.get("angle")?o[(((int)num(k.get("angle"))%360+360)%360)/45]:0; }
      else if(k.name=="stroke"){ d->strokeW=num(k.get("width")); color(k.get("color"),d->strokeC); d->dashW=num(k.get("dashWidth")); d->dashGap=num(k.get("dashGap")); }
      else if(k.name=="size"){ d->iw=num(k.get("width"),-1); d->ih=num(k.get("height"),-1); }
      else if(k.name=="padding"){ d->hasPad=true; d->padr[0]=num(k.get("left")); d->padr[1]=num(k.get("top")); d->padr[2]=num(k.get("right")); d->padr[3]=num(k.get("bottom")); } } return d; }
  auto inner=[&](const Node&k)->Drawable*{ if(auto a=k.get("drawable")) return fromAttr(vm,a); return k.kids.empty()?nullptr:build(vm,*k.kids[0]); };
  if(n.name=="selector"){ Drawable* d=mk(vm,"Landroid/graphics/drawable/StateListDrawable;"); d->type=4; for(auto&k:n.kids) if(Drawable* x=inner(*k)){ d->layers.push_back(x); d->states.push_back(stateBits(*k)); if(x->hasPad&&!d->hasPad){ d->hasPad=true; memcpy(d->padr,x->padr,sizeof d->padr); } } return d; }
  if(n.name=="layer-list"){ Drawable* d=mk(vm,"Landroid/graphics/drawable/LayerDrawable;"); d->type=2; for(auto&k:n.kids) if(Drawable* x=inner(*k)){ int g=inum(k->get("gravity"),-1); d->layers.push_back(x); d->lparams.push_back({g>=0?x->iw:-1,g>=0?x->ih:-1,(float)g,num(k->get("left")),num(k->get("top")),num(k->get("right")),num(k->get("bottom"))}); } return d; }
  if(n.name=="vector"){ Drawable* d=mk(vm,"Landroid/graphics/drawable/Drawable;"); d->type=5; d->iw=num(n.get("width"),-1); d->ih=num(n.get("height"),-1); d->vw=num(n.get("viewportWidth"),1); d->vh=num(n.get("viewportHeight"),1); for(auto&k:n.kids) if(k->name=="path"){ VecPath p; if(auto a=k->get("pathData")) p.d=a->s; color(k->get("fillColor"),p.fill); color(k->get("strokeColor"),p.stroke); p.sw=num(k->get("strokeWidth")); d->paths.push_back(p); } return d; }
  vm.warn("add-on picture type not known: "+n.name); return nullptr; }
inline Bitmap* bitmapById(VM&vm,u32 id){ static std::map<u32,Bitmap*> cache; auto it=cache.find(id); if(it!=cache.end()) return it->second; ResV r=res(id); std::vector<u8> b; if(!ready()||r.s.empty()||!pack.read(r.s,b)||!dhost.image) return nullptr; int w=0,h=0; void* img=dhost.image(b,w,h); if(!img) return nullptr; Bitmap* bm=(Bitmap*)vm.newObj("Landroid/graphics/Bitmap;"); bm->img=img; bm->w=w; bm->h=h; return cache[id]=bm; }
inline bool ends(const std::string&s,const char*e){ size_t n=strlen(e); return s.size()>=n&&s.compare(s.size()-n,n,e)==0; }
inline Drawable* drawableById(VM&vm,u32 id){ ResV r=res(id); if(r.s.empty()) return nullptr; if(ends(r.s,".xml")){ auto n=xml(r.s); return n?build(vm,*n):nullptr; } Bitmap* b=bitmapById(vm,id); if(!b) return nullptr; Drawable* d=mk(vm,"Landroid/graphics/drawable/BitmapDrawable;"); d->type=3; d->bmp=b->img; d->bw=b->w; d->bh=b->h; return d; }

// ---------------- layouts ----------------
inline void setBg(View* v,Drawable* d,bool keepPad){ v->bg=d; if(keepPad) return; for(float&p:v->pad) p=0; if(d&&d->hasPad) memcpy(v->pad,d->padr,sizeof v->pad); }
inline View* inflate(VM&vm,const Node&n,View* parent){
  std::string c; if(n.name.find('.')!=std::string::npos){ c="L"+n.name+";"; for(char&x:c) if(x=='.') x='/'; } else if(n.name=="View"||n.name=="Space") c="Landroid/view/View;"; else c="Landroid/widget/"+n.name+";";
  View* v=V(vm.construct(c,"(Landroid/content/Context;)V",{R(theContext)})); if(!v){ vm.warn("add-on page: could not make "+n.name); return nullptr; }
  if(n.name=="Space") v->vis=4;
  const char* lpc=!parent?"Landroid/view/ViewGroup$MarginLayoutParams;":parent->kind==K_LINEAR?"Landroid/widget/LinearLayout$LayoutParams;":parent->kind==K_LIST?"Landroid/widget/AbsListView$LayoutParams;":"Landroid/widget/FrameLayout$LayoutParams;";
  Obj* lp=newLP(vm,lpc,(int)num(n.get("layout_width"),-2),(int)num(n.get("layout_height"),-2)); auto L=[&](const char*k,const char*a,const char*b,const char*all){ const Attr* x=n.get(a); if(!x&&b) x=n.get(b); if(!x&&all) x=n.get(all); if(!x) x=n.get("layout_margin"); if(x) lpf(vm,lp,k)=I((s32)num(x)); };
  L("leftMargin","layout_marginLeft","layout_marginStart","layout_marginHorizontal"); L("rightMargin","layout_marginRight","layout_marginEnd","layout_marginHorizontal"); L("topMargin","layout_marginTop",nullptr,"layout_marginVertical"); L("bottomMargin","layout_marginBottom",nullptr,"layout_marginVertical");
  if(auto a=n.get("layout_weight")) lpf(vm,lp,"weight")=F(num(a)); if(auto a=n.get("layout_gravity")) lpf(vm,lp,"gravity")=I(inum(a,-1)); v->lp=lp;
  if(auto a=n.get("background")) setBg(v,fromAttr(vm,a),false); if(auto a=n.get("foreground")) v->fg=fromAttr(vm,a);
  auto P=[&](int i,const char*a,const char*b,const char*all){ const Attr* x=n.get("padding"); if(!x) x=n.get(all); if(!x) x=n.get(a); if(!x&&b) x=n.get(b); if(x) v->pad[i]=num(x); }; P(0,"paddingLeft","paddingStart","paddingHorizontal"); P(2,"paddingRight","paddingEnd","paddingHorizontal"); P(1,"paddingTop",nullptr,"paddingVertical"); P(3,"paddingBottom",nullptr,"paddingVertical");
  if(auto a=n.get("id")) v->id=(s32)a->v; if(auto a=n.get("tag")) v->tag=vm.str(a->s); if(auto a=n.get("visibility")){ int k=inum(a); v->vis=k==1?4:k==2?8:0; } if(auto a=n.get("alpha")) v->alpha=num(a,1);
  if(auto a=n.get("minHeight")) v->minH=num(a); if(auto a=n.get("minWidth")) v->minW=num(a);
  if(auto a=n.get("orientation")) v->orient=inum(a); if(auto a=n.get("gravity")){ int g=inum(a,0x33); if(!(g&7)) g|=3; if(!(g&0x70)) g|=0x30; v->gravity=g; } if(auto a=n.get("weightSum")) v->weightSum=num(a,-1);
  if(auto a=n.get("text")) v->text=U16(a->type==1?res(a->v).s:a->s); if(auto a=n.get("textSize")) v->textSize=num(a); if(auto a=n.get("textStyle")) v->faceStyle=inum(a); u32 col; if(auto a=n.get("textColor")){ if(color(a,col)) v->color=col; else if(a->type==1){ ResV r=res(a->v); auto s=r.s.empty()?nullptr:xml(r.s); if(s){ v->colors.clear(); for(auto&k:s->kids) if(color(k->get("color"),col)) v->colors.push_back({stateBits(*k),col}); if(!v->colors.empty()) v->color=v->colors.back().second; } } }
  if(auto a=n.get("singleLine")) v->single=a->v!=0; if(auto a=n.get("maxLines")) v->maxLines=inum(a); if(auto a=n.get("textAllCaps")) v->caps=a->v!=0;
  if(auto a=n.get("src")) v->imgD=fromAttr(vm,a); if(auto a=n.get("scaleType")){ static const int m[8]={0,1,2,3,4,5,6,7}; int k=inum(a,3); v->scaleType=k>=0&&k<8?m[k]:3; } if(auto a=n.get("max")) v->maxProgress=inum(a,100); if(auto a=n.get("progress")) v->progress=inum(a);
  for(auto&k:n.kids){ View* x=inflate(vm,*k,v); if(x) addChild(vm,v,x,-1,nullptr); } return v; }
inline Val inflateLayout(VM&vm,const std::string&name,View* parent,bool attach){ if(!ready()) return Val(); auto it=resid.find("layout/"+name); if(it==resid.end()) return Val(); auto n=xml(res(it->second).s); if(!n) return Val(); View* v=inflate(vm,*n,parent); if(!v) return Val(); if(parent&&attach){ addChild(vm,parent,v,-1,nullptr); return R(parent); } return R(v); }

// ---------------- files: only the game's own save folder and the menu's folders in the port's stand-in for the phone's storage ----------------
const std::u16string APPF=u"/data/data/com.t2ksports.nba2k20and/files", SDC=u"/storage/emulated/0", EXPF=u"/storage/emulated/0/RYOJINFILES";
inline const std::u16string& faceF(){ static const std::u16string s=U16("/storage/emulated/0/NBA2K20\xE2\x9E\xA2Xue Wangjia\xE2\x81\xB7\xC2\xB9\xE2\x81\xB7/Create face pinching script function"); return s; }
inline std::u16string tidy(const std::u16string&p){ std::u16string o; for(char16_t c:p) if(c!='/'||o.empty()||o.back()!='/') o+=c; while(o.size()>1&&o.back()=='/') o.pop_back(); return o; }
inline std::u16string pathOf(Obj* o){ return o&&o->extra&&o->extra->count("path")?((Str*)(*o->extra)["path"].r)->s:std::u16string(); }
inline Obj* setPath(VM&vm,Obj* o,const std::u16string&p){ if(!o->extra) o->extra=new std::map<std::string,Val>; (*o->extra)["path"]=R(vm.str(tidy(p))); return o; }
inline Obj* mkFile(VM&vm,const std::u16string&p){ return setPath(vm,vm.newObj("Ljava/io/File;"),p); }
inline bool under(const std::u16string&p,const std::u16string&d){ return p==d||(p.size()>d.size()&&p.compare(0,d.size(),d)==0&&p[d.size()]=='/'); }
// the PC path for a phone path, or nothing when the menu has no business there
inline std::wstring hostOf(const std::u16string&p,bool write,size_t* base=nullptr){ std::wstring root; std::u16string rest; if(under(p,APPF)){ root=saves; rest=p.substr(APPF.size()); } else if(under(p,SDC)){ if(write&&!under(p,EXPF)&&!under(p,faceF())) return L""; root=dhost.storage; rest=p.substr(SDC.size()); } else return L""; if(root.empty()) return L"";
  size_t i=0; while(i<rest.size()){ size_t j=rest.find(u'/',i+1); if(j==std::u16string::npos) j=rest.size(); std::u16string c=rest.substr(i+1,j-i-1); if(c.empty()||c.back()=='.'||c.back()==' ') return L""; for(char16_t x:c) if(x<32||x=='\\'||x==':'||x=='*'||x=='?'||x=='"'||x=='<'||x=='>'||x=='|') return L""; i=j; }
  if(base) *base=root.size(); return root+std::wstring(rest.begin(),rest.end()); }
inline DWORD attrs(Obj* o){ std::wstring h=hostOf(pathOf(o),false); return h.empty()?INVALID_FILE_ATTRIBUTES:GetFileAttributesW(h.c_str()); }
inline bool makeDirs(const std::u16string&p){ size_t b=0; std::wstring h=hostOf(p,true,&b); if(h.empty()) return false; for(size_t i=b+1;i<=h.size();i++) if(i==h.size()||h[i]=='/') CreateDirectoryW(h.substr(0,i).c_str(),0); DWORD a=GetFileAttributesW(h.c_str()); return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY); }
struct FileOut: Obj{ FILE* f=nullptr; };
struct ZipIn: Stream{ Pack p; std::vector<std::pair<std::string,Pack::E>> list; size_t next=0; };
struct Tick: Obj{ Obj* task=nullptr; Obj* timer=nullptr; double period=0; bool off=false; };
inline std::vector<Tick*> ticks;
inline void put(FileOut* f,const u8* d,size_t n,VM&vm){ if(!f||!f->f) vm.raise("Ljava/io/IOException;","the file is not open"); if(fwrite(d,1,n,f->f)!=n||fflush(f->f)) vm.raise("Ljava/io/IOException;","the file could not be written"); }

// ---------------- floating windows ----------------
struct Win{ View* v; Obj* lp; bool gone=false; float sw=0,sh=0,x=0,y=0; u64 hash=0; void* host=nullptr; };
inline std::vector<Win*> wins; inline Win* winTouch=nullptr;
inline Win* winOf(View* v){ for(Win* w:wins) if(w->v==v&&!w->gone) return w; return nullptr; }
inline float lpn(Obj* lp,const char*n,float d){ if(!lp||!lp->extra) return d; auto it=lp->extra->find(n); return it==lp->extra->end()?d:(float)asI(it->second); }
inline void place(Win* w,float W,float H){ View* v=w->v; float lw=lpn(w->lp,"width",-2),lh=lpn(w->lp,"height",-2); auto sp=[](float d,float max){ return d>=0?spec(EX,d):spec(d==-1?EX:AT,max); }; measure(v,sp(lw,W),sp(lh,H)); layout(v,0,0,v->mw,v->mh); w->sw=v->mw; w->sh=v->mh; int g=(int)lpn(w->lp,"gravity",0x33); if(g<0) g=0x33; float x=lpn(w->lp,"x",0),y=lpn(w->lp,"y",0);
  int hg=g&7,vg=g&0x70; w->x=hg==1?(W-w->sw)/2+x:hg==5?W-w->sw-x:x; w->y=vg==0x10?(H-w->sh)/2+y:vg==0x50?H-w->sh-y:y; }
inline void mix(u64&h,u64 v){ h=(h^v)*1099511628211ull; }
inline void mixf(u64&h,float f){ u32 x; memcpy(&x,&f,4); mix(h,x); }
inline void treeHash(View* v,u64&h){ mix(h,v->vis); if(v->vis) return; for(char16_t c:v->text) mix(h,c); mix(h,v->color); mix(h,(u64)v->bg); if(v->bg){ mix(h,v->bg->color); } mix(h,(u64)(v->bitmap?v->bitmap->img:nullptr)); mix(h,(u64)v->imgD); mix(h,(u64)v->face); for(float f:{v->alpha,v->sx,v->sy,v->tx,v->ty,v->x,v->y,v->w,v->h}) mixf(h,f); for(View* k:v->kids) treeHash(k,h); }
inline void winDown(Win* w,float rx,float ry){ winTouch=w; Touch keep=touch; touch=Touch(); std::vector<View*> path; hitPath(w->v,rx-w->x,ry-w->y,path); (void)keep; menuvm::guard([&]{ for(size_t i=path.size();i-->0;) if(deliverRaw(path[i],0,rx-w->x,ry-w->y,rx,ry)){ touch.target=path[i]; break; } }); }
inline void winMove(float rx,float ry,int act){ Win* w=winTouch; if(!w||w->gone||!touch.target) return; View* t=touch.target; menuvm::guard([&]{ deliverRaw(t,act,rx-w->x,ry-w->y,rx,ry); }); if(act==1){ touch=Touch(); winTouch=nullptr; } }

// ---------------- animations of the floating windows, in real time ----------------
struct Leaf{ Anim* a; double t0,t1; int phase=0; };
struct Run{ Anim* root; double at; std::vector<Leaf> l; bool done=false; };
inline std::vector<Run*> runs;
inline bool moving(){ return !runs.empty()||winTouch; }
inline bool inWin(View* v){ while(v&&v->parent) v=v->parent; return v&&winOf(v); }
inline bool forWin(Anim* a){ if(inWin(a->target)) return true; for(Obj* p:a->parts) if(auto x=dynamic_cast<Anim*>(p)) if(forWin(x)) return true; return false; }
inline double lay(Run* r,Anim* a,double t,double dur){ if(a->durSet) dur=a->dur; double end=t+a->delay; if(a->parts.empty()) end+=dur<0?a->dur:dur; else { double at=end; for(Obj* p:a->parts) if(auto x=dynamic_cast<Anim*>(p)){ double e=lay(r,x,a->seq?at:t+a->delay,dur); if(a->seq) at=e; end=std::max(end,e); } } r->l.push_back({a,t+a->delay,end}); return end; }
inline void tell(Anim* a,const char* m){ if(!a->listener) return; menuvm::guard([&]{ VM& vm=*menuvm::vm; if(Method* q=vm.lookup(a->listener->k,std::string(m)+"(Landroid/animation/Animator;)V")){ Args g; g.v={R(a->listener),R(a)}; vm.invoke(q,g); } }); }
inline float curve(Anim* a,float t){ if(a->curve==1){ t-=1; return t*t*((a->tension+1)*t+a->tension)+1; } return cosf((t+1)*3.14159265f)/2+0.5f; }
inline void stepAnims(){ double n=nowMs(); for(size_t i=0;i<runs.size();i++){ Run* r=runs[i]; for(size_t k=0;k<r->l.size()&&!r->done;k++){ Leaf& f=r->l[k]; double t=n-r->at; if(f.phase==2||t<f.t0) continue; Anim* a=f.a; if(!f.phase){ f.phase=1; tell(a,"onAnimationStart"); } float x=f.t1>f.t0?(float)std::min(1.0,(t-f.t0)/(f.t1-f.t0)):1; if(a->target&&!a->props.empty()&&!a->vals.empty()){ float c=curve(a,x); size_t m=a->vals.size(); float v=m==1?a->vals[0]:a->vals[0]+(a->vals[m-1]-a->vals[0])*(x>=1?1:c); applyProp(a->target,a->props[0].first,v); } if(x>=1){ f.phase=2; if(a==r->root) r->done=true; tell(a,"onAnimationEnd"); } } }
  for(size_t i=0;i<runs.size();) if(runs[i]->done){ delete runs[i]; runs.erase(runs.begin()+i); } else i++; }
inline bool startTimed(Anim* a){ if(!forWin(a)) return false; for(Run* r:runs) if(r->root==a&&!r->done) return true; Run* r=new Run{a,nowMs()}; lay(r,a,0,-1); runs.push_back(r); return true; }

inline std::string sizeText(double n){ const char* u[]={"B","kB","MB","GB","TB"}; int i=0; while(n>900&&i<4){ n/=1000; i++; } char b[40]; snprintf(b,40,i&&n<100?"%.2f %s":"%.0f %s",n,u[i]); return b; }
inline void disk(s64&fr,s64&tot){ ULARGE_INTEGER a{},t{},f{}; std::wstring p=dhost.storage.substr(0,dhost.storage.find(L"/fs/")==std::wstring::npos?dhost.storage.size():dhost.storage.find(L"/fs/")); if(!GetDiskFreeSpaceExW(p.c_str(),&a,&t,&f)){ fr=tot=0; return; } fr=(s64)a.QuadPart; tot=(s64)t.QuadPart; }

inline void install(VM& vm){
  auto N=[&](const std::string&c,const std::string&m,Native fn){ vm.natives[c+"->"+m]=fn; }; auto O=[&](const std::string&k,Native fn){ vm.overrides[k]=fn; }; auto NOP=[](VM&,Args&)->Val{ return Val(); }; auto SELF=[](VM&,Args&a)->Val{ return R(a.o(0)); };
  // ---- the add-on package ----
  const std::string PL="Lpers/shengsheng/windowmod/AssetsPluginResLoader;->";
  O(PL+"init(Landroid/content/Context;Ljava/lang/String;)Z",[](VM&vm,Args&a)->Val{ return Z(ready(U8(vm.toStr(a.o(2))))); });
  O(PL+"inflatePluginLayout(Ljava/lang/String;Ljava/lang/String;Landroid/view/ViewGroup;Z)Landroid/view/View;",[](VM&vm,Args&a)->Val{ return inflateLayout(vm,U8(vm.toStr(a.o(1))),V(a.o(3)),a.z(4)); });
  O(PL+"getResId(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)I",[](VM&vm,Args&a)->Val{ if(!ready()) return I(0); auto it=resid.find(U8(vm.toStr(a.o(2)))+"/"+U8(vm.toStr(a.o(1)))); return I(it==resid.end()?0:(s32)it->second); });
  O(PL+"getPluginResources()Landroid/content/res/Resources;",[](VM&vm,Args&)->Val{ return ready()?R(vm.newObj("Landroid/content/res/Resources;")):Val(); });
  O(PL+"release()V",NOP);
  auto dec=[](VM&vm,Args&a)->Val{ Bitmap* b=ready()?bitmapById(vm,(u32)a.i(1)):nullptr; if(a.size()>2&&a.o(2)){ pf(a.o(2),"outWidth")=I(b?b->w:-1); pf(a.o(2),"outHeight")=I(b?b->h:-1); if(asI(pf(a.o(2),"inJustDecodeBounds"))) return Val(); } return R(b); };
  N("Landroid/graphics/BitmapFactory;","decodeResource(Landroid/content/res/Resources;I)Landroid/graphics/Bitmap;",dec); N("Landroid/graphics/BitmapFactory;","decodeResource(Landroid/content/res/Resources;ILandroid/graphics/BitmapFactory$Options;)Landroid/graphics/Bitmap;",dec);
  N("Landroid/graphics/BitmapFactory$Options;","<init>()V",NOP);
  // ---- views ----
  const std::string VW="Landroid/view/View;", TV="Landroid/widget/TextView;";
  { static std::function<void(View*,bool)> sel; sel=[](View* v,bool s){ v->selected=s; for(View* k:v->kids) sel(k,s); }; N(VW,"setSelected(Z)V",[](VM&,Args&a)->Val{ sel(V(a.o(0)),a.z(1)); return Val(); }); N(VW,"isSelected()Z",[](VM&,Args&a)->Val{ return Z(V(a.o(0))->selected); }); }
  N(VW,"setOnLongClickListener(Landroid/view/View$OnLongClickListener;)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); v->longClick=a.o(1); if(a.o(1)) v->clickable=true; return Val(); });
  N(VW,"getDisplay()Landroid/view/Display;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/view/Display;")); });
  N(TV,"setHeight(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->fixH=(float)a.i(1); return Val(); }); N(TV,"setWidth(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->fixW=(float)a.i(1); return Val(); });
  N(TV,"setTextColor(Landroid/content/res/ColorStateList;)V",[](VM&,Args&a)->Val{ if(a.o(1)&&a.o(1)->extra&&a.o(1)->extra->count("c")) V(a.o(0))->color=(u32)asI((*a.o(1)->extra)["c"]); return Val(); });
  N(TV,"setTextColor(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->color=(u32)a.i(1); V(a.o(0))->colors.clear(); return Val(); });
  N("Landroid/widget/ProgressBar;","getIndeterminateDrawable()Landroid/graphics/drawable/Drawable;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/graphics/drawable/Drawable;")); });
  N("Landroid/graphics/drawable/GradientDrawable;","setStroke(IIFF)V",[](VM&,Args&a)->Val{ Drawable* d=(Drawable*)a.o(0); d->strokeW=(float)a.i(1); d->strokeC=(u32)a.i(2); d->dashW=a.f(3); d->dashGap=a.f(4); return Val(); });
  N("Landroid/graphics/Paint;","setPathEffect(Landroid/graphics/PathEffect;)Landroid/graphics/PathEffect;",[](VM&,Args&a)->Val{ pf(a.o(0),"dash")=R(a.o(1)); return R(a.o(1)); });
  N("Landroid/graphics/DashPathEffect;","<init>([FF)V",[](VM&,Args&a)->Val{ pf(a.o(0),"v")=R(a.o(1)); return Val(); });
  N(VW,"onSizeChanged(IIII)V",NOP); N(VW,"onDraw(Landroid/graphics/Canvas;)V",NOP);
  // ---- lists filled by an adapter ----
  const std::string LV="Landroid/widget/ListView;", AV="Landroid/widget/AdapterView;", AA="Landroid/widget/ArrayAdapter;", BA="Landroid/widget/BaseAdapter;"; static std::vector<View*> lists;
  auto refill=[](View* v){ if(v->extra) v->extra->erase("filled"); };
  N(LV,"setAdapter(Landroid/widget/ListAdapter;)V",[refill](VM&,Args&a)->Val{ View* v=V(a.o(0)); v->adapter=a.o(1); refill(v); if(std::find(lists.begin(),lists.end(),v)==lists.end()) lists.push_back(v); return Val(); });
  N(AV,"setOnItemClickListener(Landroid/widget/AdapterView$OnItemClickListener;)V",[](VM&,Args&a)->Val{ V(a.o(0))->itemClick=a.o(1); V(a.o(0))->clickable=true; return Val(); });
  N(AV,"setOnItemLongClickListener(Landroid/widget/AdapterView$OnItemLongClickListener;)V",[](VM&,Args&a)->Val{ V(a.o(0))->itemLong=a.o(1); V(a.o(0))->clickable=true; return Val(); });
  N("Landroid/widget/AbsListView;","setSelection(I)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); s32 i=a.i(1); v->scrollY=i>0&&i<(s32)v->kids.size()?v->kids[i]->y:0; return Val(); });
  vm.nsuper[AA]=BA; vm.nsuper[BA]="Ljava/lang/Object;";
  auto al=[](Obj* o)->ListO*{ return o->extra&&o->extra->count("list")?dynamic_cast<ListO*>((*o->extra)["list"].r):nullptr; }; auto changed=[refill](VM&,Args&a)->Val{ for(View* v:lists) if(v->adapter==a.o(0)) refill(v); return Val(); };
  N(BA,"<init>()V",NOP); N(BA,"notifyDataSetChanged()V",changed); N(BA,"notifyDataSetInvalidated()V",changed);
  auto initL=[](VM&vm,Args&a)->Val{ Obj* l=a.o((int)a.size()-1); if(auto x=dynamic_cast<Arr*>(l)){ ListO* n=(ListO*)vm.newObj("Ljava/util/ArrayList;"); for(auto&v:x->v) n->v.push_back(v.r); l=n; } if(!l) l=vm.newObj("Ljava/util/ArrayList;"); pf(a.o(0),"list")=R(l); return Val(); };
  N(AA,"<init>(Landroid/content/Context;ILjava/util/List;)V",initL); N(AA,"<init>(Landroid/content/Context;I[Ljava/lang/Object;)V",initL); N(AA,"<init>(Landroid/content/Context;I)V",[](VM&vm,Args&a)->Val{ pf(a.o(0),"list")=R(vm.newObj("Ljava/util/ArrayList;")); return Val(); });
  N(AA,"getCount()I",[al](VM&,Args&a)->Val{ auto l=al(a.o(0)); return I(l?(s32)l->v.size():0); }); N(AA,"getItem(I)Ljava/lang/Object;",[al](VM&,Args&a)->Val{ auto l=al(a.o(0)); s32 i=a.i(1); return R(l&&i>=0&&i<(s32)l->v.size()?l->v[i]:nullptr); }); N(AA,"getItemId(I)J",[](VM&,Args&a)->Val{ return J(a.i(1)); });
  N(AA,"getContext()Landroid/content/Context;",[](VM&,Args&)->Val{ return R(theContext); });
  N(AA,"clear()V",[al,changed](VM&vm,Args&a)->Val{ if(auto l=al(a.o(0))) l->v.clear(); return changed(vm,a); }); N(AA,"add(Ljava/lang/Object;)V",[al,changed](VM&vm,Args&a)->Val{ if(auto l=al(a.o(0))) l->v.push_back(a.o(1)); return changed(vm,a); });
  N(AA,"addAll(Ljava/util/Collection;)V",[al,changed](VM&vm,Args&a)->Val{ auto l=al(a.o(0)); auto s=dynamic_cast<ListO*>(a.o(1)); if(l&&s){ auto c=s->v; l->v.insert(l->v.end(),c.begin(),c.end()); } return changed(vm,a); });
  N(AA,"getView(ILandroid/view/View;Landroid/view/ViewGroup;)Landroid/view/View;",[al](VM&vm,Args&a)->Val{ auto l=al(a.o(0)); View* v=V(vm.construct("Landroid/widget/TextView;","(Landroid/content/Context;)V",{R(theContext)})); float d=dhost.density; v->id=0x1020014; v->minH=48*d; v->pad[0]=v->pad[2]=16*d; v->gravity=0x13; v->textSize=16*d; s32 i=a.i(1); if(l&&i>=0&&i<(s32)l->v.size()) v->text=vm.toStr(l->v[i]); return R(v); });
  // ---- files ----
  const std::string FC="Ljava/io/File;", FO="Ljava/io/FileOutputStream;", FI="Ljava/io/FileInputStream;", CX="Landroid/content/Context;";
  vm.nstatics[FC+"->separator"]=[&vm]{ return R(vm.str("/")); }; vm.nstatics[FC+"->separatorChar"]=[]{ return I('/'); };
  N(FC,"<init>(Ljava/lang/String;)V",[](VM&vm,Args&a)->Val{ setPath(vm,a.o(0),vm.toStr(a.o(1))); return Val(); });
  N(FC,"<init>(Ljava/io/File;Ljava/lang/String;)V",[](VM&vm,Args&a)->Val{ setPath(vm,a.o(0),(a.o(1)?pathOf(a.o(1))+u"/":u"")+vm.toStr(a.o(2))); return Val(); });
  N(FC,"<init>(Ljava/lang/String;Ljava/lang/String;)V",[](VM&vm,Args&a)->Val{ setPath(vm,a.o(0),(a.o(1)?vm.toStr(a.o(1))+u"/":u"")+vm.toStr(a.o(2))); return Val(); });
  for(auto d:{"exists()Z","canRead()Z"}) N(FC,d,[](VM&,Args&a)->Val{ return Z(attrs(a.o(0))!=INVALID_FILE_ATTRIBUTES); });
  N(FC,"isFile()Z",[](VM&,Args&a)->Val{ DWORD t=attrs(a.o(0)); return Z(t!=INVALID_FILE_ATTRIBUTES&&!(t&FILE_ATTRIBUTE_DIRECTORY)); }); N(FC,"isDirectory()Z",[](VM&,Args&a)->Val{ DWORD t=attrs(a.o(0)); return Z(t!=INVALID_FILE_ATTRIBUTES&&(t&FILE_ATTRIBUTE_DIRECTORY)); });
  N(FC,"mkdirs()Z",[](VM&,Args&a)->Val{ return Z(makeDirs(pathOf(a.o(0)))); }); N(FC,"mkdir()Z",[](VM&,Args&a)->Val{ return Z(makeDirs(pathOf(a.o(0)))); });
  auto info=[](Obj* o,WIN32_FILE_ATTRIBUTE_DATA&d){ std::wstring h=hostOf(pathOf(o),false); return !h.empty()&&GetFileAttributesExW(h.c_str(),GetFileExInfoStandard,&d); };
  N(FC,"length()J",[info](VM&,Args&a)->Val{ WIN32_FILE_ATTRIBUTE_DATA d; return J(info(a.o(0),d)?(s64)((u64)d.nFileSizeHigh<<32|d.nFileSizeLow):0); });
  N(FC,"lastModified()J",[info](VM&,Args&a)->Val{ WIN32_FILE_ATTRIBUTE_DATA d; return J(info(a.o(0),d)?(s64)(((u64)d.ftLastWriteTime.dwHighDateTime<<32|d.ftLastWriteTime.dwLowDateTime)/10000-11644473600000ull):0); });
  N(FC,"listFiles()[Ljava/io/File;",[](VM&vm,Args&a)->Val{ std::u16string p=pathOf(a.o(0)); std::wstring h=hostOf(p,false); if(h.empty()) return Val(); WIN32_FIND_DATAW d; HANDLE f=FindFirstFileW((h+L"/*").c_str(),&d); if(f==INVALID_HANDLE_VALUE) return Val(); std::vector<Val> r; do{ std::wstring n=d.cFileName; if(n==L"."||n==L"..") continue; r.push_back(R(mkFile(vm,p+u"/"+std::u16string(n.begin(),n.end())))); } while(FindNextFileW(f,&d)); FindClose(f); Arr* x=vm.arr("[Ljava/io/File;",0); x->v=r; return R(x); });
  N(FC,"getName()Ljava/lang/String;",[](VM&vm,Args&a)->Val{ std::u16string p=pathOf(a.o(0)); return R(vm.str(p.substr(p.rfind(u'/')==std::u16string::npos?0:p.rfind(u'/')+1))); });
  for(auto d:{"getAbsolutePath()Ljava/lang/String;","getPath()Ljava/lang/String;","toString()Ljava/lang/String;","getCanonicalPath()Ljava/lang/String;"}) N(FC,d,[](VM&vm,Args&a)->Val{ return R(vm.str(pathOf(a.o(0)))); });
  N(FC,"getParentFile()Ljava/io/File;",[](VM&vm,Args&a)->Val{ std::u16string p=pathOf(a.o(0)); size_t i=p.rfind(u'/'); return i==std::u16string::npos||p.size()<2?Val():R(mkFile(vm,i?p.substr(0,i):u"/")); }); N(FC,"getParent()Ljava/lang/String;",[](VM&vm,Args&a)->Val{ std::u16string p=pathOf(a.o(0)); size_t i=p.rfind(u'/'); return i==std::u16string::npos||p.size()<2?Val():R(vm.str(i?p.substr(0,i):u"/")); });
  N(FC,"delete()Z",[](VM&,Args&a)->Val{ std::wstring h=hostOf(pathOf(a.o(0)),true); if(h.empty()) return Z(false); DWORD t=GetFileAttributesW(h.c_str()); if(t==INVALID_FILE_ATTRIBUTES) return Z(false); return Z((t&FILE_ATTRIBUTE_DIRECTORY)?RemoveDirectoryW(h.c_str())!=0:DeleteFileW(h.c_str())!=0); });
  N(FC,"renameTo(Ljava/io/File;)Z",[](VM&,Args&a)->Val{ std::wstring h=hostOf(pathOf(a.o(0)),true),t=hostOf(pathOf(a.o(1)),true); return Z(!h.empty()&&!t.empty()&&MoveFileExW(h.c_str(),t.c_str(),MOVEFILE_REPLACE_EXISTING)); });
  N(FC,"createNewFile()Z",[](VM&,Args&a)->Val{ std::wstring h=hostOf(pathOf(a.o(0)),true); if(h.empty()) return Z(false); HANDLE f=CreateFileW(h.c_str(),GENERIC_WRITE,0,0,CREATE_NEW,0,0); if(f==INVALID_HANDLE_VALUE) return Z(false); CloseHandle(f); return Z(true); });
  for(auto d:{"getFreeSpace()J","getUsableSpace()J"}) N(FC,d,[](VM&,Args&)->Val{ s64 f,t; disk(f,t); return J(f); }); N(FC,"getTotalSpace()J",[](VM&,Args&a)->Val{ s64 f,t; disk(f,t); return J(pathOf(a.o(0))==u"/data"?0:t); });
  N(CX,"getFilesDir()Ljava/io/File;",[](VM&vm,Args&)->Val{ return R(mkFile(vm,APPF)); }); N(CX,"getCacheDir()Ljava/io/File;",[](VM&vm,Args&)->Val{ return R(mkFile(vm,u"/data/data/com.t2ksports.nba2k20and/cache")); }); N(CX,"getObbDir()Ljava/io/File;",[](VM&vm,Args&)->Val{ return R(mkFile(vm,u"/obb")); });
  N("Landroid/os/Environment;","getExternalStorageDirectory()Ljava/io/File;",[](VM&vm,Args&)->Val{ return R(mkFile(vm,SDC)); }); N("Landroid/os/Environment;","getDataDirectory()Ljava/io/File;",[](VM&vm,Args&)->Val{ return R(mkFile(vm,u"/data")); });
  N("Landroid/text/format/Formatter;","formatFileSize(Landroid/content/Context;J)Ljava/lang/String;",[](VM&vm,Args&a)->Val{ return R(vm.str(sizeText((double)a.l(1)))); });
  vm.nmake[FO]=[]{ return new FileOut; }; vm.nsuper[FI]="Ljava/io/InputStream;"; vm.nsuper[FO]="Ljava/io/OutputStream;";
  auto openIn=[](VM&vm,Obj* o,const std::u16string&p){ std::wstring h=hostOf(tidy(p),false); FILE* f=h.empty()?nullptr:_wfopen(h.c_str(),L"rb"); if(!f) vm.raise("Ljava/io/FileNotFoundException;",U8(p)+": open failed: ENOENT (No such file or directory)"); auto s=(Stream*)o; _fseeki64(f,0,SEEK_END); s64 n=_ftelli64(f); _fseeki64(f,0,SEEK_SET); if(n<0||n>(256ll<<20)){ fclose(f); vm.raise("Ljava/io/IOException;","the file is too large"); } s->d.resize((size_t)n); bool ok=fread(s->d.data(),1,s->d.size(),f)==s->d.size(); fclose(f); if(!ok) vm.raise("Ljava/io/IOException;","the file could not be read"); };
  N(FI,"<init>(Ljava/lang/String;)V",[openIn](VM&vm,Args&a)->Val{ openIn(vm,a.o(0),vm.toStr(a.o(1))); return Val(); }); N(FI,"<init>(Ljava/io/File;)V",[openIn](VM&vm,Args&a)->Val{ openIn(vm,a.o(0),pathOf(a.o(1))); return Val(); });
  auto openOut=[](VM&vm,Obj* o,const std::u16string&p,bool app){ std::wstring h=hostOf(tidy(p),true); FILE* f=h.empty()?nullptr:_wfopen(h.c_str(),app?L"ab":L"wb"); if(!f) vm.raise("Ljava/io/FileNotFoundException;",U8(p)+": open failed: EACCES (Permission denied)"); ((FileOut*)o)->f=f; };
  N(FO,"<init>(Ljava/lang/String;)V",[openOut](VM&vm,Args&a)->Val{ openOut(vm,a.o(0),vm.toStr(a.o(1)),false); return Val(); }); N(FO,"<init>(Ljava/io/File;)V",[openOut](VM&vm,Args&a)->Val{ openOut(vm,a.o(0),pathOf(a.o(1)),false); return Val(); });
  N(FO,"<init>(Ljava/io/File;Z)V",[openOut](VM&vm,Args&a)->Val{ openOut(vm,a.o(0),pathOf(a.o(1)),a.z(2)); return Val(); }); N(FO,"<init>(Ljava/lang/String;Z)V",[openOut](VM&vm,Args&a)->Val{ openOut(vm,a.o(0),vm.toStr(a.o(1)),a.z(2)); return Val(); });
  auto wr=[](VM&vm,Args&a)->Val{ Arr* x=(Arr*)a.o(1); if(!x) vm.raise("Ljava/lang/NullPointerException;","write"); s32 o=a.size()>2?a.i(2):0,n=a.size()>3?a.i(3):(s32)x->v.size(); if(o<0||n<0||o+n>(s32)x->v.size()) vm.raise("Ljava/lang/IndexOutOfBoundsException;","write"); std::vector<u8> b(n); for(s32 i=0;i<n;i++) b[i]=(u8)asI(x->v[o+i]); put(dynamic_cast<FileOut*>(a.o(0)),b.data(),b.size(),vm); return Val(); };
  auto cl=[](VM&,Args&a)->Val{ if(auto f=dynamic_cast<FileOut*>(a.o(0))) if(f->f){ fclose(f->f); f->f=nullptr; } return Val(); };
  for(auto c:{FO,std::string("Ljava/io/OutputStream;")}){ N(c,"write([B)V",wr); N(c,"write([BII)V",wr); N(c,"flush()V",NOP); N(c,"close()V",cl); N(c,"write(I)V",[](VM&vm,Args&a)->Val{ u8 b=(u8)a.i(1); put(dynamic_cast<FileOut*>(a.o(0)),&b,1,vm); return Val(); }); }
  // the menu's own coding of exported saves, done in one go: byte by byte in the menu's code would take minutes for a roster
  auto xorAll=[](VM&vm,Args&a)->Val{ auto s=dynamic_cast<Stream*>(a.o(0)); auto k=(Arr*)a.o(2); if(!s||!a.o(1)) vm.raise("Ljava/lang/NullPointerException;","encryptStream"); if(!k||k->v.empty()) vm.raise("Ljava/lang/IllegalArgumentException;","Key cannot be empty"); std::vector<u8> b(s->d.begin()+std::min(s->pos,s->d.size()),s->d.end()); for(size_t i=0;i<b.size();i++) b[i]^=(u8)asI(k->v[i%k->v.size()]); s->pos=s->d.size(); auto f=dynamic_cast<FileOut*>(a.o(1)); put(f,b.data(),b.size(),vm); fclose(f->f); f->f=nullptr; return Val(); };
  for(auto c:{"Lpers/shengsheng/windowmod/GameSaveManagerDialog$XorEncryptUtil;","Lpers/shengsheng/windowmod/mianmenu/page/DirectoryPage$XorEncryptUtil;"}) O(std::string(c)+"->encryptStream(Ljava/io/InputStream;Ljava/io/OutputStream;[B)V",xorAll);
  const std::string ZI="Ljava/util/zip/ZipInputStream;", ZE="Ljava/util/zip/ZipEntry;"; vm.nsuper[ZI]="Ljava/io/InputStream;"; vm.nmake[ZI]=[]{ return new ZipIn; };
  N(ZI,"<init>(Ljava/io/InputStream;)V",[](VM&,Args&a)->Val{ auto z=(ZipIn*)a.o(0); if(auto s=dynamic_cast<Stream*>(a.o(1))) if(z->p.open(s->d)) for(auto&e:z->p.m) z->list.push_back(e); return Val(); });
  N(ZI,"getNextEntry()"+ZE,[ZE](VM&vm,Args&a)->Val{ auto z=(ZipIn*)a.o(0); z->d.clear(); z->pos=0; if(z->next>=z->list.size()) return Val(); auto&e=z->list[z->next++]; if(e.first.back()!='/'&&!z->p.read(e.second,z->d)) vm.raise("Ljava/io/IOException;","the archive is damaged"); Obj* o=vm.newObj(ZE); pf(o,"name")=R(vm.str(e.first)); return R(o); });
  N(ZI,"closeEntry()V",NOP); N(ZI,"close()V",NOP); N(ZE,"getName()Ljava/lang/String;",[](VM&,Args&a)->Val{ return pf(a.o(0),"name"); }); N(ZE,"isDirectory()Z",[](VM&vm,Args&a)->Val{ std::u16string s=vm.toStr(pf(a.o(0),"name").r); return Z(!s.empty()&&s.back()=='/'); });
  // the game's network stays off, as everywhere in the port; the menu shows its own "download failed" text
  N("Ljava/net/URL;","<init>(Ljava/lang/String;)V",NOP); N("Ljava/net/URL;","openConnection()Ljava/net/URLConnection;",[](VM&vm,Args&)->Val{ vm.raise("Ljava/io/IOException;"," downloads are not available on PC"); return Val(); });
  const std::string AT="Landroid/os/AsyncTask;"; N(AT,"<init>()V",NOP); N(AT,"onPreExecute()V",NOP); N(AT,"onPostExecute(Ljava/lang/Object;)V",NOP); N(AT,"onProgressUpdate([Ljava/lang/Object;)V",NOP); N(AT,"publishProgress([Ljava/lang/Object;)V",[](VM&vm,Args&a)->Val{ vm.callVirtual(a.o(0),"onProgressUpdate","([Ljava/lang/Object;)V",{a.v[1]}); return Val(); });
  N(AT,"executeOnExecutor(Ljava/util/concurrent/Executor;[Ljava/lang/Object;)"+AT,[](VM&,Args&a)->Val{ pf(a.o(0),"args")=a.v[2]; post(a.o(0),0); return R(a.o(0)); }); N(AT,"execute([Ljava/lang/Object;)"+AT,[](VM&,Args&a)->Val{ pf(a.o(0),"args")=a.v[1]; post(a.o(0),0); return R(a.o(0)); });
  N(AT,"run()V",[](VM&vm,Args&a)->Val{ vm.callVirtual(a.o(0),"onPreExecute","()V",{}); Val r=vm.callVirtual(a.o(0),"doInBackground","([Ljava/lang/Object;)Ljava/lang/Object;",{pf(a.o(0),"args")}); vm.callVirtual(a.o(0),"onPostExecute","(Ljava/lang/Object;)V",{r}); return Val(); });
  // ---- text patterns ----
  { Native old=vm.natives["Ljava/lang/String;->replaceAll(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;"]; N("Ljava/lang/String;","replaceAll(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;",[old](VM&vm,Args&a)->Val{ std::u16string s=vm.toStr(a.o(0)),f=vm.toStr(a.o(1)),t=vm.toStr(a.o(2)); bool re=false; for(size_t i=0;i<f.size()&&!re;i++){ if(f[i]=='\\'&&i+1<f.size()){ char16_t c=f[++i]; re=(c>='a'&&c<='z')||(c>='A'&&c<='Z'); } else re=std::u16string(u".[](){}*+?^$|").find(f[i])!=std::u16string::npos; } if(!re) return old(vm,a);
      try{ std::wregex r(std::wstring(f.begin(),f.end())); std::wstring o=std::regex_replace(std::wstring(s.begin(),s.end()),r,std::wstring(t.begin(),t.end())); return R(vm.str(std::u16string(o.begin(),o.end()))); } catch(std::regex_error&){ vm.warn("text pattern not supported: "+U8(f)); return R(a.o(0)); } }); }
  N("Ljava/lang/String;","matches(Ljava/lang/String;)Z",[](VM&vm,Args&a)->Val{ std::u16string s=vm.toStr(a.o(0)),f=vm.toStr(a.o(1)); try{ static std::map<std::u16string,std::wregex> cache; auto it=cache.find(f); if(it==cache.end()) it=cache.emplace(f,std::wregex(std::wstring(f.begin(),f.end()))).first; return Z(std::regex_match(std::wstring(s.begin(),s.end()),it->second)); } catch(std::regex_error&){ vm.warn("text pattern not supported: "+U8(f)); return Z(false); } });
  N("Ljava/util/Collections;","reverseOrder()Ljava/util/Comparator;",[](VM&vm,Args&)->Val{ Obj* o=vm.newObj("Ljava/util/Comparator;"); pf(o,"rev")=I(1); return R(o); });
  N("Ljava/util/Collections;","sort(Ljava/util/List;Ljava/util/Comparator;)V",[](VM&vm,Args&a)->Val{ auto l=dynamic_cast<ListO*>(a.o(0)); Obj* c=a.o(1); if(!l) return Val(); bool rev=c&&c->extra&&c->extra->count("rev"); auto natural=[&](Obj*x,Obj*y){ auto p=dynamic_cast<Box*>(x),q=dynamic_cast<Box*>(y); return p&&q?asI(p->v)<asI(q->v):vm.toStr(x)<vm.toStr(y); }; std::stable_sort(l->v.begin(),l->v.end(),[&](Obj*x,Obj*y){ return !c?natural(x,y):rev?natural(y,x):asI(vm.callVirtual(c,"compare","(Ljava/lang/Object;Ljava/lang/Object;)I",{R(x),R(y)}))<0; }); return Val(); });
  // ---- timers, clock, phone information ----
  N("Ljava/util/Calendar;","getInstance()Ljava/util/Calendar;",[](VM&vm,Args&)->Val{ Obj* o=vm.newObj("Ljava/util/Calendar;"); pf(o,"t")=J((s64)time(nullptr)); return R(o); });
  N("Ljava/util/Calendar;","get(I)I",[](VM&,Args&a)->Val{ time_t t=(time_t)asJ(pf(a.o(0),"t")); tm* m=localtime(&t); switch(a.i(1)){ case 1: return I(m->tm_year+1900); case 2: return I(m->tm_mon); case 5: return I(m->tm_mday); case 6: return I(m->tm_yday+1); case 7: return I(m->tm_wday+1); case 9: return I(m->tm_hour>=12); case 10: return I(m->tm_hour%12); case 11: return I(m->tm_hour); case 12: return I(m->tm_min); case 13: return I(m->tm_sec); } return I(0); });
  N("Ljava/lang/Class;","forName(Ljava/lang/String;)Ljava/lang/Class;",[](VM&vm,Args&a)->Val{ std::string n="L"+U8(vm.toStr(a.o(0)))+";"; for(char&c:n) if(c=='.') c='/'; Obj* o=vm.newObj("Ljava/lang/Class;"); pf(o,"name")=R(vm.str(n)); return R(o); });
  N("Ljava/lang/Class;","getMethod(Ljava/lang/String;[Ljava/lang/Class;)Ljava/lang/reflect/Method;",[](VM&vm,Args&a)->Val{ vm.raise("Ljava/lang/NoSuchMethodException;",U8(vm.toStr(a.o(1)))); return Val(); });
  const std::string TI="Ljava/util/Timer;", TT="Ljava/util/TimerTask;"; vm.nmake["Lport/Tick;"]=[]{ return new Tick; };
  auto every=[](VM&vm,Obj* timer,Obj* task,double first,double period){ Tick* t=(Tick*)vm.newObj("Lport/Tick;"); t->task=task; t->timer=timer; t->period=period; ticks.push_back(t); post(t,first); };
  N("Lport/Tick;","run()V",[](VM&vm,Args&a)->Val{ Tick* t=(Tick*)a.o(0); auto drop=[&]{ ticks.erase(std::remove(ticks.begin(),ticks.end(),t),ticks.end()); }; if(t->off){ drop(); return Val(); } if(t->period>0) post(t,std::max(t->period,16.0)); else drop(); vm.callVirtual(t->task,"run","()V",{}); return Val(); });
  N(TI,"schedule(Ljava/util/TimerTask;J)V",[every](VM&vm,Args&a)->Val{ every(vm,a.o(0),a.o(1),(double)a.l(2),0); return Val(); }); for(auto d:{"schedule(Ljava/util/TimerTask;JJ)V","scheduleAtFixedRate(Ljava/util/TimerTask;JJ)V"}) N(TI,d,[every](VM&vm,Args&a)->Val{ every(vm,a.o(0),a.o(1),(double)a.l(2),(double)a.l(3)); return Val(); });
  N(TI,"cancel()V",[](VM&,Args&a)->Val{ for(Tick* t:ticks) if(t->timer==a.o(0)) t->off=true; return Val(); }); N(TI,"purge()I",[](VM&,Args&)->Val{ return I(0); }); N(TT,"cancel()Z",[](VM&,Args&a)->Val{ for(Tick* t:ticks) if(t->task==a.o(0)) t->off=true; return Z(true); });
  auto now=[](Obj* o){ pf(o,"t")=J((s64)std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()); };
  N("Ljava/util/Date;","<init>()V",[now](VM&,Args&a)->Val{ now(a.o(0)); return Val(); }); N("Ljava/util/Date;","<init>(J)V",[](VM&,Args&a)->Val{ pf(a.o(0),"t")=a.v[1]; return Val(); }); N("Ljava/util/Date;","getTime()J",[](VM&,Args&a)->Val{ return pf(a.o(0),"t"); });
  const std::string DF="Ljava/text/SimpleDateFormat;"; auto fmt=[](VM&,Args&a)->Val{ pf(a.o(0),"p")=a.v[1]; return Val(); }; N(DF,"<init>(Ljava/lang/String;)V",fmt); N(DF,"<init>(Ljava/lang/String;Ljava/util/Locale;)V",fmt);
  N(DF,"format(Ljava/util/Date;)Ljava/lang/String;",[](VM&vm,Args&a)->Val{ std::u16string p=vm.toStr(pf(a.o(0),"p").r); time_t t=(time_t)(asJ(pf(a.o(1),"t"))/1000); tm* m=localtime(&t); std::string o; for(size_t i=0;i<p.size();){ char16_t c=p[i]; size_t n=1; while(i+n<p.size()&&p[i+n]==c) n++; i+=n; int v=-1; switch(c){ case 'y': v=m->tm_year+1900; if(n==2) v%=100; break; case 'M': v=m->tm_mon+1; break; case 'd': v=m->tm_mday; break; case 'H': v=m->tm_hour; break; case 'h': v=(m->tm_hour+11)%12+1; break; case 'm': v=m->tm_min; break; case 's': v=m->tm_sec; break; } if(v<0) o+=U8(std::u16string(n,c)); else { char b[24]; snprintf(b,24,"%0*d",(int)n,v); o+=b; } } return R(vm.str(o)); });
  N(CX,"getSystemService(Ljava/lang/String;)Ljava/lang/Object;",[old=vm.natives[CX+"->getSystemService(Ljava/lang/String;)Ljava/lang/Object;"]](VM&vm,Args&a)->Val{ std::u16string n=vm.toStr(a.o(1)); if(n==u"batterymanager") return R(vm.newObj("Landroid/os/BatteryManager;")); if(n==u"activity") return R(vm.newObj("Landroid/app/ActivityManager;")); return old(vm,a); });
  N("Landroid/os/BatteryManager;","getIntProperty(I)I",[](VM&,Args&)->Val{ SYSTEM_POWER_STATUS p; return I(GetSystemPowerStatus(&p)&&p.BatteryLifePercent<=100?p.BatteryLifePercent:100); });
  N("Landroid/app/ActivityManager$MemoryInfo;","<init>()V",NOP); N("Landroid/app/ActivityManager;","getMemoryInfo(Landroid/app/ActivityManager$MemoryInfo;)V",[](VM&,Args&a)->Val{ MEMORYSTATUSEX m{sizeof m}; GlobalMemoryStatusEx(&m); pf(a.o(1),"availMem")=J((s64)m.ullAvailPhys); pf(a.o(1),"totalMem")=J((s64)m.ullTotalPhys); return Val(); });
  const std::string MW="Lpers/shengsheng/windowmod/menu/MyWindowManager;"; N(MW,"nativeInitHook()V",NOP); N(MW,"nativeUnHook()V",NOP); N(MW,"nativeGetFps()F",[](VM&,Args&)->Val{ return F(fpsNow?fpsNow():0); });
  N("Ljava/lang/System;","getProperty(Ljava/lang/String;)Ljava/lang/String;",[](VM&vm,Args&a)->Val{ std::u16string n=vm.toStr(a.o(0)); if(n==u"os.version") return R(vm.str("Windows")); if(n==u"line.separator") return R(vm.str("\n")); return Val(); });
  O("Lpers/shengsheng/windowmod/menu/DeviceInfoUtil;->getRealStorage(Landroid/content/Context;)Ljava/lang/String;",[](VM&vm,Args&)->Val{ s64 f,t; disk(f,t); return R(vm.str(sizeText((double)t))); });
  // ---- animations ----
  timedAnim=startTimed; const std::string AN="Landroid/animation/Animator;"; auto An=[](Obj* o){ return (Anim*)o; };
  N(AN,"isRunning()Z",[](VM&,Args&a)->Val{ for(Run* r:runs) if(r->root==a.o(0)&&!r->done) return Z(true); return Z(false); });
  N(AN,"cancel()V",[](VM&,Args&a)->Val{ for(size_t i=0;i<runs.size();i++) if(runs[i]->root==a.o(0)&&!runs[i]->done){ runs[i]->done=true; tell(runs[i]->root,"onAnimationCancel"); tell(runs[i]->root,"onAnimationEnd"); break; } return Val(); });
  for(auto c:{"Landroid/animation/ValueAnimator;","Landroid/animation/ObjectAnimator;","Landroid/animation/AnimatorSet;"}){ std::string cs=c; N(cs,"setDuration(J)"+cs,[An](VM&,Args&a)->Val{ An(a.o(0))->dur=(double)a.l(1); An(a.o(0))->durSet=true; return R(a.o(0)); }); N(cs,"setStartDelay(J)V",[An](VM&,Args&a)->Val{ An(a.o(0))->delay=(double)a.l(1); return Val(); });
    N(cs,"setInterpolator(Landroid/animation/TimeInterpolator;)V",[An](VM&,Args&a)->Val{ Obj* i=a.o(1); An(a.o(0))->curve=i&&i->k->name.find("Overshoot")!=std::string::npos?1:0; if(i&&i->extra&&i->extra->count("t")) An(a.o(0))->tension=asF((*i->extra)["t"]); return Val(); }); }
  N("Landroid/view/animation/OvershootInterpolator;","<init>(F)V",[](VM&,Args&a)->Val{ pf(a.o(0),"t")=a.v[1]; return Val(); }); N("Landroid/view/animation/AccelerateDecelerateInterpolator;","<init>()V",NOP);
  { const std::string k="Landroid/animation/AnimatorSet;->playSequentially([Landroid/animation/Animator;)V"; Native old=vm.natives[k]; vm.natives[k]=[old,An](VM&vm,Args&a)->Val{ An(a.o(0))->seq=true; return old(vm,a); }; }
  // ---- floating windows ----
  const std::string WM="Landroid/view/WindowManager;";
  N(WM,"addView(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V",[](VM&vm,Args&a)->Val{ View* v=V(a.o(1)); if(!v) return Val(); if(winOf(v)) vm.raise("Ljava/lang/IllegalStateException;","View has already been added to the window manager."); wins.push_back(new Win{v,a.o(2)}); return Val(); });
  auto rm=[](VM&,Args&a)->Val{ if(Win* w=winOf(V(a.o(1)))) w->gone=true; return Val(); }; N(WM,"removeView(Landroid/view/View;)V",rm); N(WM,"removeViewImmediate(Landroid/view/View;)V",rm);
  N(WM,"updateViewLayout(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V",[](VM&,Args&a)->Val{ if(Win* w=winOf(V(a.o(1)))) w->lp=a.o(2); return Val(); });
}
}
#pragma pop_macro("D")
#pragma pop_macro("N")
