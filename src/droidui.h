#pragma once
#pragma push_macro("N")
#pragma push_macro("D")
#undef N
#undef D
// Android-style measure / layout / drawing / touch for the view tree the menu code builds (droidview.h), drawn with GDI+.
#include "menuvm.h"
#include <gdiplus.h>

namespace droidui {
using namespace droid; namespace G=Gdiplus;
const s32 EX=0x40000000, AT=(s32)0x80000000, UN=0;
inline s32 spec(s32 mode,float size){ return mode|((s32)std::max(0.f,size)&0x3fffffff); }
inline s32 mode(s32 s){ return s&(s32)0xc0000000; } inline float size(s32 s){ return (float)(s&0x3fffffff); }
inline float resolve(float want,s32 s){ s32 m=mode(s); return m==EX?size(s):m==AT?std::min(want,size(s)):want; }
inline float lpv(View* v,const char* n,float def=0){ if(!v->lp||!v->lp->extra) return def; auto it=v->lp->extra->find(n); if(it==v->lp->extra->end()) return def; return n[0]=='w'&&n[1]=='e'?asF(it->second):(float)asI(it->second); }
inline float lw(View*v){ return lpv(v,"width",-2); } inline float lh(View*v){ return lpv(v,"height",-2); }
inline float mL(View*v){ return lpv(v,"leftMargin"); } inline float mT(View*v){ return lpv(v,"topMargin"); } inline float mR(View*v){ return lpv(v,"rightMargin"); } inline float mB(View*v){ return lpv(v,"bottomMargin"); }
inline float weight(View*v){ return lpv(v,"weight",0); } inline int lgrav(View*v){ return (int)lpv(v,"gravity",-1); }
inline bool gone(View*v){ return v->vis==8; }
inline s32 childSpec(s32 parent,float padding,float dim){ s32 m=mode(parent); float s=std::max(0.f,size(parent)-padding);
  if(dim>=0) return spec(EX,dim); if(dim==-1){ if(m==EX) return spec(EX,s); if(m==AT) return spec(AT,s); return spec(UN,0); } if(m==EX||m==AT) return spec(AT,s); return spec(UN,0); }

// ---------------- fonts and text ----------------
inline G::FontFamily* defaultFamily(){ static G::FontFamily* f=nullptr; if(!f){ f=new G::FontFamily(L"Segoe UI"); if(f->GetLastStatus()!=G::Ok){ delete f; f=G::FontFamily::GenericSansSerif()->Clone(); } } return f; }
inline G::FontFamily* fam(View* v){ G::FontFamily* f=v->face&&v->face->font?(G::FontFamily*)v->face->font:nullptr; return f?f:defaultFamily(); }
inline int fstyle(View* v){ int s=v->faceStyle|(v->face?v->face->style:0); G::FontFamily* f=fam(v); int gs=(s&1?G::FontStyleBold:0)|(s&2?G::FontStyleItalic:0); if(gs&&!f->IsStyleAvailable(gs)) gs=0; return gs; }
// a picture of the menu: only its size is read at first, it is unpacked when it is first drawn (the menu has some 250, most never looked at)
struct Pic{ std::vector<unsigned char> raw; G::Image* im=nullptr; int w=0,h=0; bool tried=false;
  static G::Image* unpack(const std::vector<unsigned char>& b){ if(b.empty()) return nullptr; HGLOBAL hg=GlobalAlloc(GMEM_MOVEABLE,b.size()); if(!hg) return nullptr; memcpy(GlobalLock(hg),b.data(),b.size()); GlobalUnlock(hg); IStream* st=nullptr; if(CreateStreamOnHGlobal(hg,TRUE,&st)!=S_OK) return nullptr; G::Bitmap* t=G::Bitmap::FromStream(st); st->Release(); if(!t||t->GetLastStatus()!=G::Ok){ delete t; return nullptr; } G::Bitmap* own=t->Clone(0,0,t->GetWidth(),t->GetHeight(),PixelFormat32bppPARGB); delete t; return own; }
  G::Image* get(){ if(!im&&!tried){ tried=true; im=unpack(raw); std::vector<unsigned char>().swap(raw); } return im; }
  static Pic* make(const std::vector<unsigned char>& b,int& w,int& h){ Pic* p=new Pic; static const unsigned char sig[8]={0x89,'P','N','G',13,10,26,10}; auto be=[&](size_t i){ return (int)(b[i]<<24|b[i+1]<<16|b[i+2]<<8|b[i+3]); };
    if(b.size()>45&&!memcmp(b.data(),sig,8)&&!memcmp(b.data()+12,"IHDR",4)&&be(16)>0&&be(20)>0){ p->w=be(16); p->h=be(20); p->raw=b; } else { p->tried=true; p->im=unpack(b); if(!p->im){ delete p; return nullptr; } p->w=p->im->GetWidth(); p->h=p->im->GetHeight(); } w=p->w; h=p->h; return p; } };
inline G::Image* pic(void* p){ return p?((Pic*)p)->get():nullptr; }
inline G::Graphics& measurer(){ static G::Bitmap* b=new G::Bitmap(4,4,PixelFormat32bppPARGB); static G::Graphics* g=new G::Graphics(b); static bool init=false; if(!init){ init=true; g->SetTextRenderingHint(G::TextRenderingHintAntiAlias); } return *g; }
inline const G::StringFormat& tfmt(){ static G::StringFormat* f=nullptr; if(!f){ f=G::StringFormat::GenericTypographic()->Clone(); f->SetFormatFlags(f->GetFormatFlags()|G::StringFormatFlagsMeasureTrailingSpaces|G::StringFormatFlagsNoWrap); f->SetTrimming(G::StringTrimmingNone); } return *f; }
inline std::wstring WS(const std::u16string& s){ return std::wstring(s.begin(),s.end()); }
inline float textWidth(G::FontFamily* f,int style,float px,const std::u16string& s){ if(s.empty()||px<=0) return 0; static std::unordered_map<std::string,float> cache; std::string key=std::to_string((uintptr_t)f)+"|"+std::to_string(style)+"|"+std::to_string(px)+"|"+U8(s); auto it=cache.find(key); if(it!=cache.end()) return it->second;
  G::Font fo(f,px,style,G::UnitPixel); G::RectF r; std::wstring w=WS(s); measurer().MeasureString(w.c_str(),(int)w.size(),&fo,G::PointF(0,0),&tfmt(),&r); if(cache.size()>20000) cache.clear(); return cache[key]=r.Width; }
inline float lineH(G::FontFamily* f,int style,float px){ UINT16 em=f->GetEmHeight(style), ls=f->GetLineSpacing(style); float h=em?px*ls/em:px*1.17f; return std::max(h,px*1.05f); }
inline std::u16string shownText(View* v){ std::u16string t=v->text; if(v->caps) for(auto&c:t) c=(char16_t)towupper(c); return t; }
inline std::vector<std::u16string> wrap(View* v,const std::u16string& text,float maxW){ std::vector<std::u16string> out; G::FontFamily* f=fam(v); int st=fstyle(v);
  std::vector<std::u16string> paras; { std::u16string cur; for(char16_t c:text){ if(c=='\n'){ paras.push_back(cur); cur.clear(); } else cur+=c; } paras.push_back(cur); }
  for(auto&p:paras){ if(v->single||maxW<=0||textWidth(f,st,v->textSize,p)<=maxW+0.5f){ out.push_back(p); continue; }
    std::u16string line; size_t i=0; while(i<p.size()){ size_t j=i; bool cjk=p[i]>=0x2E80; if(!cjk){ while(j<p.size()&&p[j]!=' '&&p[j]<0x2E80) j++; while(j<p.size()&&p[j]==' ') j++; } else j=i+1; if(j==i) j=i+1;
      std::u16string word=p.substr(i,j-i); if(!line.empty()&&textWidth(f,st,v->textSize,line+word)>maxW){ out.push_back(line); line.clear(); }
      if(line.empty()&&textWidth(f,st,v->textSize,word)>maxW&&word.size()>1){ for(char16_t c:word){ if(!line.empty()&&textWidth(f,st,v->textSize,line+c)>maxW){ out.push_back(line); line.clear(); } line+=c; } } else line+=word; i=j; }
    out.push_back(line); }
  if(v->single&&out.size()>1) out.resize(1); if(v->maxLines>0&&(int)out.size()>v->maxLines) out.resize(v->maxLines); return out; }
inline bool isText(View* v){ return v->kind==K_TEXT||v->kind==K_BUTTON||v->kind==K_EDIT||v->kind==K_CHECK; }

// ---------------- measure ----------------
void measure(View* v,s32 ws,s32 hs);
inline void measureKid(View* p,View* c,s32 ws,s32 hs,float usedW,float usedH){ measure(c,childSpec(ws,p->pad[0]+p->pad[2]+mL(c)+mR(c)+usedW,lw(c)),childSpec(hs,p->pad[1]+p->pad[3]+mT(c)+mB(c)+usedH,lh(c))); }
inline void fillList(View* v){ if(!v->adapter||!menuvm::vm) return; VM& vm=*menuvm::vm; if(v->extra&&v->extra->count("filled")) return; if(!v->extra) v->extra=new std::map<std::string,Val>; (*v->extra)["filled"]=I(1);
  try{ s32 n=asI(vm.callVirtual(v->adapter,"getCount","()I",{})); for(View* k:v->kids) k->parent=nullptr; v->kids.clear(); for(s32 i=0;i<n&&i<500;i++){ View* c=V(vm.callVirtual(v->adapter,"getView","(ILandroid/view/View;Landroid/view/ViewGroup;)Landroid/view/View;",{I(i),Val(),R(v)}).r); if(!c) continue; if(c->parent) removeChild(c->parent,c); if(!c->lp) c->lp=newLP(vm,"Landroid/widget/AbsListView$LayoutParams;",-1,-2); c->parent=v; c->tags[-77]=boxI(vm,i); v->kids.push_back(c); } } catch(JThrow&e){ vm.log("list: "+vm.describe(e.ex)); } }
inline void measureLinear(View* v,s32 ws,s32 hs){ bool vert=v->orient==1; float total=0, maxCross=0, wsum=0; bool matchCross=false; s32 mainS=vert?hs:ws, crossS=vert?ws:hs;
  for(View* c:v->kids){ if(gone(c)) continue; float w=weight(c); wsum+=w; float dimMain=vert?lh(c):lw(c); float mm=vert?mT(c)+mB(c):mL(c)+mR(c), mc=vert?mL(c)+mR(c):mT(c)+mB(c);
    if(w>0&&mode(mainS)==EX&&dimMain==0){ total+=mm; c->mw=c->mh=0; } else { if(vert) measureKid(v,c,ws,hs,0,wsum==0?total:0); else measureKid(v,c,ws,hs,wsum==0?total:0,0); total+=(vert?c->mh:c->mw)+mm; }
    float cd=vert?lw(c):lh(c); if(mode(crossS)!=EX&&cd==-1) matchCross=true; maxCross=std::max(maxCross,(vert?c->mw:c->mh)+mc); }
  float padMain=vert?v->pad[1]+v->pad[3]:v->pad[0]+v->pad[2], padCross=vert?v->pad[0]+v->pad[2]:v->pad[1]+v->pad[3];
  float mainSize=resolve(std::max(total+padMain,vert?v->minH:v->minW),mainS);
  if(wsum>0){ float delta=mainSize-padMain-total; float ws2=v->weightSum>0?v->weightSum:wsum; total=0; maxCross=0;
    for(View* c:v->kids){ if(gone(c)) continue; float w=weight(c); float mm=vert?mT(c)+mB(c):mL(c)+mR(c), mc=vert?mL(c)+mR(c):mT(c)+mB(c);
      if(w>0){ float share=delta*w/ws2; delta-=share; ws2-=w; float dimMain=vert?lh(c):lw(c); float cur=vert?c->mh:c->mw; float sz=(dimMain==0&&mode(mainS)==EX)?share:cur+share; sz=std::max(0.f,sz);
        if(vert) measure(c,childSpec(ws,padCross+mc,lw(c)),spec(EX,sz)); else measure(c,spec(EX,sz),childSpec(hs,padCross+mc,lh(c))); }
      total+=(vert?c->mh:c->mw)+mm; maxCross=std::max(maxCross,(vert?c->mw:c->mh)+mc); }
    if(mode(mainS)!=EX) mainSize=resolve(std::max(total+padMain,vert?v->minH:v->minW),mainS); }
  float crossSize=resolve(std::max(maxCross+padCross,vert?v->minW:v->minH),crossS);
  if(matchCross) for(View* c:v->kids){ if(gone(c)) continue; float cd=vert?lw(c):lh(c); if(cd!=-1) continue; float mc=vert?mL(c)+mR(c):mT(c)+mB(c); float sz=std::max(0.f,crossSize-padCross-mc);
    if(vert) measure(c,spec(EX,sz),spec(EX,c->mh)); else measure(c,spec(EX,c->mw),spec(EX,sz)); }
  if(vert){ v->mw=crossSize; v->mh=mainSize; } else { v->mw=mainSize; v->mh=crossSize; } }
inline void measureFrame(View* v,s32 ws,s32 hs){ float mw=0,mh=0; std::vector<View*> match; bool all=v->kind==K_FLIPPER;
  for(size_t i=0;i<v->kids.size();i++){ View* c=v->kids[i]; if(gone(c)&&!all) continue; s32 cws=ws, chs=hs; if(v->kind==K_SCROLL) chs=spec(UN,0); if(v->kind==K_HSCROLL) cws=spec(UN,0);
    if(v->kind==K_SCROLL||v->kind==K_HSCROLL){ measure(c,v->kind==K_HSCROLL?spec(UN,0):childSpec(ws,v->pad[0]+v->pad[2]+mL(c)+mR(c),lw(c)),v->kind==K_SCROLL?spec(UN,0):childSpec(hs,v->pad[1]+v->pad[3]+mT(c)+mB(c),lh(c))); }
    else measureKid(v,c,cws,chs,0,0);
    mw=std::max(mw,c->mw+mL(c)+mR(c)); mh=std::max(mh,c->mh+mT(c)+mB(c)); if((mode(ws)!=EX&&lw(c)==-1)||(mode(hs)!=EX&&lh(c)==-1)) match.push_back(c); }
  v->mw=resolve(std::max(mw+v->pad[0]+v->pad[2],v->minW),ws); v->mh=resolve(std::max(mh+v->pad[1]+v->pad[3],v->minH),hs);
  if(v->kind!=K_SCROLL&&v->kind!=K_HSCROLL) for(View* c:match){ s32 a=lw(c)==-1?spec(EX,std::max(0.f,v->mw-v->pad[0]-v->pad[2]-mL(c)-mR(c))):childSpec(spec(EX,v->mw),v->pad[0]+v->pad[2]+mL(c)+mR(c),lw(c));
      s32 b=lh(c)==-1?spec(EX,std::max(0.f,v->mh-v->pad[1]-v->pad[3]-mT(c)-mB(c))):childSpec(spec(EX,v->mh),v->pad[1]+v->pad[3]+mT(c)+mB(c),lh(c)); measure(c,a,b); }
  if(v->kind==K_SCROLL&&!v->kids.empty()&&v->extra&&v->extra->count("fill")){ } }
inline void measure(View* v,s32 ws,s32 hs){
  if(v->kind==K_LIST) fillList(v);
  if(v->kind==K_LINEAR||v->kind==K_LIST){ if(v->kind==K_LIST) v->orient=1; measureLinear(v,ws,v->kind==K_LIST?spec(UN,0):hs); if(v->kind==K_LIST){ v->extra=v->extra?v->extra:new std::map<std::string,Val>; (*v->extra)["content"]=F(v->mh); v->mh=resolve(v->mh,hs); } return; }
  if(v->kind==K_FRAME||v->kind==K_SCROLL||v->kind==K_HSCROLL||v->kind==K_FLIPPER){ measureFrame(v,ws,hs); return; }
  float cw=0,ch=0;
  if(isText(v)){ std::u16string t=shownText(v); bool hint=t.empty()&&!v->hint.empty(); if(hint) t=v->hint; G::FontFamily* f=fam(v); int st=fstyle(v);
    float avail=mode(ws)==UN?0:size(ws)-v->pad[0]-v->pad[2]; std::vector<std::u16string> lines=wrap(v,t,avail); float w=0; for(auto&l:lines) w=std::max(w,textWidth(f,st,v->textSize,l)+v->letter*v->textSize*l.size());
    cw=std::ceil(w); ch=std::ceil(lineH(f,st,v->textSize)*std::max<size_t>(1,lines.size())); if(v->kind==K_CHECK) ch=std::max(ch,32*dhost.density); }
  else if(v->kind==K_IMAGE){ if(v->bitmap){ cw=(float)v->bitmap->w; ch=(float)v->bitmap->h; } else if(v->imgD&&v->imgD->bw){ cw=(float)v->imgD->bw; ch=(float)v->imgD->bh; } }
  else if(v->kind==K_PROGRESS||v->kind==K_SEEK){ ch=(v->kind==K_SEEK?32:4)*dhost.density; }
  v->mw=resolve(v->fixW>0?v->fixW:std::max(cw+v->pad[0]+v->pad[2],v->minW),ws); v->mh=resolve(v->fixH>0?v->fixH:std::max(ch+v->pad[1]+v->pad[3],v->minH),hs);
  if(v->kind==K_IMAGE&&(mode(ws)!=EX||mode(hs)!=EX)&&cw>0&&ch>0){ // keep the picture's shape like adjustViewBounds-free FIT_CENTER does for wrap sizes
    if(mode(ws)==EX&&mode(hs)!=EX&&lh(v)==-2) v->mh=resolve(v->mw*ch/cw,hs); else if(mode(hs)==EX&&mode(ws)!=EX&&lw(v)==-2) v->mw=resolve(v->mh*cw/ch,ws); } }

// ---------------- layout ----------------
void layout(View* v,float x,float y,float w,float h);
inline float hAlign(int g,float space){ int hg=g&7; return hg==1?space/2:hg==5?space:0; }
inline float vAlign(int g,float space){ int vg=g&0x70; return vg==0x10?space/2:vg==0x50?space:0; }
inline void layout(View* v,float x,float y,float w,float h){ v->x=x; v->y=y; v->w=w; v->h=h;
  float L=v->pad[0],T=v->pad[1],Wc=w-v->pad[0]-v->pad[2],Hc=h-v->pad[1]-v->pad[3];
  if(v->kind==K_LINEAR||v->kind==K_LIST){ bool vert=v->orient==1; float total=0; for(View* c:v->kids) if(!gone(c)) total+=vert?c->mh+mT(c)+mB(c):c->mw+mL(c)+mR(c);
    float pos=vert?T+(v->kind==K_LIST?0:vAlign(v->gravity,Hc-total)):L+hAlign(v->gravity,Wc-total);
    for(View* c:v->kids){ if(gone(c)) continue; int g=lgrav(c); if(g<0) g=v->gravity;
      if(vert){ pos+=mT(c); float cx=L+mL(c)+hAlign(g,Wc-c->mw-mL(c)-mR(c)); layout(c,cx,pos,c->mw,c->mh); pos+=c->mh+mB(c); }
      else { pos+=mL(c); float cy=T+mT(c)+vAlign(g,Hc-c->mh-mT(c)-mB(c)); layout(c,pos,cy,c->mw,c->mh); pos+=c->mw+mR(c); } }
    if(v->kind==K_LIST){ float content=total+v->pad[1]+v->pad[3]; v->scrollY=std::max(0.f,std::min(v->scrollY,content-h)); } return; }
  if(v->kind==K_FRAME||v->kind==K_FLIPPER||v->kind==K_SCROLL||v->kind==K_HSCROLL){
    for(size_t i=0;i<v->kids.size();i++){ View* c=v->kids[i]; if(gone(c)) continue; int g=lgrav(c); if(g<0) g=0x33; float cx=L+mL(c)+hAlign(g,Wc-c->mw-mL(c)-mR(c)), cy=T+mT(c)+vAlign(g,Hc-c->mh-mT(c)-mB(c));
      if(v->kind==K_SCROLL||v->kind==K_HSCROLL){ cx=L+mL(c); cy=T+mT(c); } layout(c,cx,cy,c->mw,c->mh); }
    if(v->kind==K_SCROLL&&!v->kids.empty()){ float content=v->kids[0]->mh+v->pad[1]+v->pad[3]+mT(v->kids[0])+mB(v->kids[0]); v->scrollY=std::max(0.f,std::min(v->scrollY,content-h)); }
    if(v->kind==K_HSCROLL&&!v->kids.empty()){ float content=v->kids[0]->mw+v->pad[0]+v->pad[2]+mL(v->kids[0])+mR(v->kids[0]); v->scrollX=std::max(0.f,std::min(v->scrollX,content-w)); } } }
inline bool scrolls(View* v){ return v->kind==K_SCROLL||v->kind==K_HSCROLL||v->kind==K_LIST; }
inline bool shownKid(View* p,size_t i){ return p->kind!=K_FLIPPER||(int)i==p->shown; }

// ---------------- drawing ----------------
inline G::Color C(u32 c,float a=1){ return G::Color((BYTE)std::lround(((c>>24)&255)*std::max(0.f,std::min(1.f,a))),(BYTE)(c>>16),(BYTE)(c>>8),(BYTE)c); }
inline void path(G::GraphicsPath& p,float x,float y,float w,float h,const float* r4){ // r4: tl,tr,br,bl
  float m=std::min(w,h)/2; float r[4]; for(int i=0;i<4;i++) r[i]=std::max(0.f,std::min(r4[i],m)); if(r[0]+r[1]+r[2]+r[3]<0.5f){ p.AddRectangle(G::RectF(x,y,w,h)); return; }
  auto arc=[&](float ax,float ay,float rr,float start){ if(rr<0.5f){ float px=start==180?ax:start==270?ax:ax, py=ay; (void)px; (void)py; p.AddLine(ax+(start==270||start==0?rr*2:0),ay+(start==0||start==90?rr*2:0),ax+(start==270||start==0?rr*2:0),ay+(start==0||start==90?rr*2:0)); } else p.AddArc(ax,ay,rr*2,rr*2,start,90); };
  arc(x,y,r[0],180); arc(x+w-2*r[1],y,r[1],270); arc(x+w-2*r[2],y+h-2*r[2],r[2],0); arc(x,y+h-2*r[3],r[3],90); p.CloseFigure(); }
inline bool customDraw(G::Graphics& g,Drawable* d,float x,float y,float w,float h,float alpha);
inline int curState=0;                                         // state of the view being drawn: 1 selected, 2 pressed
inline void vecPath(G::GraphicsPath& p,const std::string& d){ const char* c=d.c_str(); float x=0,y=0,sx=0,sy=0; char op=0; auto sk=[&]{ while(*c&&(isspace((u8)*c)||*c==',')) c++; }; auto num=[&]{ sk(); char* e; float v=strtof(c,&e); if(e==c) c=c+strlen(c); else c=e; return v; };
  for(sk();*c;sk()){ if(isalpha((u8)*c)) op=*c++; if(!op) return; bool r=islower((u8)op); float bx=r?x:0,by=r?y:0; switch(toupper(op)){ case 'M': x=bx+num(); y=by+num(); sx=x; sy=y; p.StartFigure(); op=r?'l':'L'; break; case 'L':{ float a=bx+num(),b=by+num(); p.AddLine(x,y,a,b); x=a; y=b; break; } case 'H':{ float a=bx+num(); p.AddLine(x,y,a,y); x=a; break; } case 'V':{ float b=by+num(); p.AddLine(x,y,x,b); y=b; break; }
      case 'Q':{ float q=bx+num(),w=by+num(),a=bx+num(),b=by+num(); p.AddBezier(x,y,x+2.f/3*(q-x),y+2.f/3*(w-y),a+2.f/3*(q-a),b+2.f/3*(w-b),a,b); x=a; y=b; break; } case 'C':{ float q=bx+num(),w=by+num(),e=bx+num(),f=by+num(),a=bx+num(),b=by+num(); p.AddBezier(x,y,q,w,e,f,a,b); x=a; y=b; break; } case 'Z': p.CloseFigure(); x=sx; y=sy; op=0; break; default: return; } } }
inline void drawDrawable(G::Graphics& g,Drawable* d,float x,float y,float w,float h,float alpha){ if(!d||w<=0||h<=0) return;
  if(d->type==4){ for(size_t i=0;i<d->layers.size();i++) if((d->states[i]&~curState)==0){ drawDrawable(g,d->layers[i],x,y,w,h,alpha); return; } return; }
  if(d->type==5){ G::GraphicsState st=g.Save(); g.TranslateTransform(x,y); g.ScaleTransform(w/d->vw,h/d->vh); for(auto&q:d->paths){ G::GraphicsPath p; vecPath(p,q.d); if(q.fill>>24){ G::SolidBrush b(C(q.fill,alpha)); g.FillPath(&b,&p); } if(q.sw>0&&(q.stroke>>24)){ G::Pen pen(C(q.stroke,alpha),q.sw); g.DrawPath(&pen,&p); } } g.Restore(st); return; }
  if(d->k&&d->k->f&&customDraw(g,d,x,y,w,h,alpha)) return;
  if(d->type==2){ for(size_t i=0;i<d->layers.size();i++){ float lx=x,ly=y,lw2=w,lh2=h; if(i<d->lparams.size()){ auto&p=d->lparams[i]; lx+=p[3]; ly+=p[4]; lw2-=p[3]+p[5]; lh2-=p[4]+p[6]; int gr=p[2]<0?0x77:(int)p[2];
        if(p[0]>=0){ float nw=p[0]; lx+= (gr&7)==5?lw2-nw:(gr&7)==1?(lw2-nw)/2:(gr&7)==7?0:0; if((gr&7)!=7) lw2=nw; } if(p[1]>=0){ float nh=p[1]; ly+= (gr&0x70)==0x50?lh2-nh:(gr&0x70)==0x10?(lh2-nh)/2:0; if((gr&0x70)!=0x70) lh2=nh; } }
      drawDrawable(g,d->layers[i],lx,ly,lw2,lh2,alpha); } return; }
  if(d->type==3){ if(G::Image* im=pic(d->bmp)) { G::ImageAttributes ia; G::ColorMatrix cm={1,0,0,0,0, 0,1,0,0,0, 0,0,1,0,0, 0,0,0,alpha,0, 0,0,0,0,1}; ia.SetColorMatrix(&cm); g.DrawImage(im,G::RectF(x,y,w,h),0,0,(float)im->GetWidth(),(float)im->GetHeight(),G::UnitPixel,&ia); } return; }
  float r4[4]; if(d->radii.size()>=8){ r4[0]=d->radii[0]; r4[1]=d->radii[2]; r4[2]=d->radii[4]; r4[3]=d->radii[6]; } else for(float&r:r4) r=d->radius;
  float inset=d->strokeW>0?d->strokeW/2:0; G::GraphicsPath p; if(d->shape==1) p.AddEllipse(x+inset,y+inset,w-2*inset,h-2*inset); else path(p,x+inset,y+inset,w-2*inset,h-2*inset,r4);
  if(!d->colors.empty()&&!d->hasColor){ std::vector<u32> cs=d->colors; if(cs.size()==1) cs.push_back(cs[0]);
    G::PointF a,b; switch(d->orient){ case 0: a={x,y}; b={x,y+h}; break; case 1: a={x+w,y}; b={x,y+h}; break; case 2: a={x+w,y}; b={x,y}; break; case 3: a={x+w,y+h}; b={x,y}; break; case 4: a={x,y+h}; b={x,y}; break; case 5: a={x,y+h}; b={x+w,y}; break; case 6: a={x,y}; b={x+w,y}; break; default: a={x,y}; b={x+w,y+h}; }
    if(fabsf(a.X-b.X)<0.01f&&fabsf(a.Y-b.Y)<0.01f) b.Y+=1;
    std::vector<G::Color> gc; std::vector<G::REAL> pos; for(size_t i=0;i<cs.size();i++){ gc.push_back(C(cs[i],alpha)); pos.push_back((G::REAL)i/(cs.size()-1)); }
    G::LinearGradientBrush br(a,b,gc[0],gc.back()); br.SetInterpolationColors(gc.data(),pos.data(),(int)gc.size()); br.SetWrapMode(G::WrapModeTileFlipXY); g.FillPath(&br,&p); }
  else if(d->hasColor&&(d->color>>24)){ G::SolidBrush br(C(d->color,alpha)); g.FillPath(&br,&p); }
  if(d->strokeW>0&&(d->strokeC>>24)){ G::Pen pen(C(d->strokeC,alpha),d->strokeW); if(d->dashW>0&&d->dashGap>0){ G::REAL q[2]={d->dashW/d->strokeW,d->dashGap/d->strokeW}; pen.SetDashPattern(q,2); } g.DrawPath(&pen,&p); } }
inline void drawText(G::Graphics& g,View* v,float alpha){ std::u16string t=shownText(v); u32 col=v->color; for(auto&q:v->colors) if((q.first&~curState)==0){ col=q.second; break; } if(t.empty()&&!v->hint.empty()&&v->kind==K_EDIT){ t=v->hint; col=v->hintColor; } bool caret=v->kind==K_EDIT&&focusView==v&&((GetTickCount()/530)&1)==0;
  if(t.empty()&&!caret) return; G::FontFamily* f=fam(v); int st=fstyle(v); float lhh=lineH(f,st,v->textSize);
  float L=v->pad[0]+(v->kind==K_CHECK?0:0),T=v->pad[1],W=v->w-v->pad[0]-v->pad[2],H=v->h-v->pad[1]-v->pad[3];
  std::vector<std::u16string> lines=wrap(v,t,W); float blockH=lhh*lines.size(); float y=T+vAlign(v->gravity,H-blockH);
  G::Font fo(f,v->textSize,st,G::UnitPixel); G::Region keep; g.GetClip(&keep); g.IntersectClip(G::RectF(0,0,v->w,v->h));
  for(size_t i=0;i<lines.size();i++){ std::wstring w=WS(lines[i]); float tw=textWidth(f,st,v->textSize,lines[i]); float x=L+hAlign(v->gravity,W-tw); if(v->single||v->kind==K_EDIT) x=std::max(L,x)-(v->kind==K_EDIT&&tw>W?tw-W:0);
    float ly=y+i*lhh+(lhh-v->textSize*1.0f)*0.0f;
    if(v->shC>>24&&v->shR>0){ if(v->shDx==0&&v->shDy==0){ for(int k=3;k>=1;k--){ G::SolidBrush gl(C((v->shC&0xFFFFFF)|((u32)(40/k)<<24),alpha)); float o=k*1.8f; for(int d=0;d<4;d++) g.DrawString(w.c_str(),(int)w.size(),&fo,G::PointF(x+(d==0?o:d==1?-o:0),ly+(d==2?o:d==3?-o:0)),&tfmt(),&gl); } }
      else { G::SolidBrush sb(C(v->shC,alpha*0.8f)); g.DrawString(w.c_str(),(int)w.size(),&fo,G::PointF(x+v->shDx,ly+v->shDy),&tfmt(),&sb); } }
    if(v->shader&&v->shader->colors.size()>=2){ G::PointF a(v->shader->x0,v->shader->y0), b(v->shader->x1,v->shader->y1); if(fabsf(a.X-b.X)<0.01f&&fabsf(a.Y-b.Y)<0.01f) b.X+=1; G::LinearGradientBrush br(a,b,C(v->shader->colors[0],alpha),C(v->shader->colors.back(),alpha));
      if(v->shader->colors.size()>2){ std::vector<G::Color> gc; std::vector<G::REAL> pos; for(size_t k=0;k<v->shader->colors.size();k++){ gc.push_back(C(v->shader->colors[k],alpha)); pos.push_back(k<v->shader->pos.size()?v->shader->pos[k]:(G::REAL)k/(v->shader->colors.size()-1)); } pos.front()=0; pos.back()=1; br.SetInterpolationColors(gc.data(),pos.data(),(int)gc.size()); }
      br.SetWrapMode(v->shader->tile==0?G::WrapModeTileFlipXY:G::WrapModeTile); g.DrawString(w.c_str(),(int)w.size(),&fo,G::PointF(x,ly),&tfmt(),&br); }
    else { G::SolidBrush b(C(col,alpha)); g.DrawString(w.c_str(),(int)w.size(),&fo,G::PointF(x,ly),&tfmt(),&b); }
    if(caret&&i+1==lines.size()){ float cx=x+(v->text.empty()?0:tw); G::Pen p(C(v->color,alpha),std::max(1.f,v->textSize/14)); g.DrawLine(&p,cx+1,ly+lhh*0.1f,cx+1,ly+lhh*0.9f); } }
  g.SetClip(&keep); }
inline void drawImage(G::Graphics& g,View* v,float alpha){ G::Image* img=v->bitmap?pic(v->bitmap->img):v->imgD&&v->imgD->type==3?pic(v->imgD->bmp):nullptr;
  float L=v->pad[0],T=v->pad[1],W=v->w-v->pad[0]-v->pad[2],H=v->h-v->pad[1]-v->pad[3]; if(W<=0||H<=0) return;
  if(!img){ if(v->imgD) drawDrawable(g,v->imgD,L,T,W,H,alpha); return; }
  float iw=(float)img->GetWidth(), ih=(float)img->GetHeight(); float dx=L,dy=T,dw=W,dh=H; int st=v->scaleType;
  if(st!=1){ float s=st==6?std::max(W/iw,H/ih):st==5?1.f:st==7?std::min(1.f,std::min(W/iw,H/ih)):std::min(W/iw,H/ih); dw=iw*s; dh=ih*s; dx=L+(st==2?0:st==4?W-dw:(W-dw)/2); dy=T+(st==2?0:st==4?H-dh:(H-dh)/2); }
  G::Region keep; g.GetClip(&keep); g.IntersectClip(G::RectF(L,T,W,H)); G::ImageAttributes ia; G::ColorMatrix cm={1,0,0,0,0, 0,1,0,0,0, 0,0,1,0,0, 0,0,0,alpha,0, 0,0,0,0,1}; ia.SetColorMatrix(&cm);
  g.DrawImage(img,G::RectF(dx,dy,dw,dh),0,0,iw,ih,G::UnitPixel,&ia); g.SetClip(&keep); }
inline void drawCheck(G::Graphics& g,View* v,float alpha){ float s=18*dhost.density, x=6*dhost.density, y=(v->h-s)/2; G::GraphicsPath p; float r4[4]={2*dhost.density,2*dhost.density,2*dhost.density,2*dhost.density}; path(p,x,y,s,s,r4);
  if(v->checked){ G::SolidBrush b(C(0xFF26A69A,alpha)); g.FillPath(&b,&p); G::Pen pen(C(0xFFFFFFFF,alpha),2*dhost.density); G::PointF pts[3]={{x+s*0.2f,y+s*0.52f},{x+s*0.42f,y+s*0.74f},{x+s*0.8f,y+s*0.3f}}; g.DrawLines(&pen,pts,3); }
  else { G::Pen pen(C(0x8A000000|(v->color&0xFFFFFF),alpha),2*dhost.density); g.DrawPath(&pen,&p); } }
inline void viewOnDraw(G::Graphics& g,View* v,float alpha);
inline void draw(G::Graphics& g,View* v,float parentAlpha){ if(v->vis!=0) return; float a=parentAlpha*v->alpha; if(a<=0.003f) return;
  G::GraphicsState s=g.Save(); g.TranslateTransform(v->x+v->tx,v->y+v->ty); if(v->sx!=1||v->sy!=1){ g.TranslateTransform(v->w/2,v->h/2); g.ScaleTransform(v->sx,v->sy); g.TranslateTransform(-v->w/2,-v->h/2); }
  if(v->kind==K_EDIT&&!v->bg){ G::Pen p(C(focusView==v?0xFF26A69A:0x8AFFFFFF&(v->color|0xFF000000),a),(focusView==v?2:1)*dhost.density); g.DrawLine(&p,4*dhost.density,v->h-8*dhost.density,v->w-4*dhost.density,v->h-8*dhost.density); }
  curState=(v->selected?1:0)|(v->pressed?2:0);
  drawDrawable(g,v->bg,0,0,v->w,v->h,a);
  if(v->pressed&&v->bg==nullptr&&(v->click)) { G::SolidBrush b(C(0x1F000000,a)); g.FillRectangle(&b,0.f,0.f,v->w,v->h); }
  if(v->kind==K_CHECK) drawCheck(g,v,a);
  if(v->k->f) viewOnDraw(g,v,a);
  if(isText(v)) drawText(g,v,a); else if(v->kind==K_IMAGE) drawImage(g,v,a);
  else if(v->kind==K_PROGRESS||v->kind==K_SEEK){ float f=v->maxProgress>0?std::min(1.f,std::max(0.f,(float)v->progress/v->maxProgress)):0; float th=4*dhost.density, y=(v->h-th)/2; G::SolidBrush b1(C(0x40FFFFFF,a)), b2(C(0xFF26A69A,a)); g.FillRectangle(&b1,v->pad[0],y,v->w-v->pad[0]-v->pad[2],th); g.FillRectangle(&b2,v->pad[0],y,(v->w-v->pad[0]-v->pad[2])*f,th); }
  if(!v->kids.empty()){ G::Region keep; g.GetClip(&keep); g.IntersectClip(G::RectF(0,0,v->w,v->h)); g.TranslateTransform(-v->scrollX*(v->kind==K_HSCROLL),-v->scrollY*(v->kind==K_SCROLL||v->kind==K_LIST));
    for(size_t i=0;i<v->kids.size();i++) if(shownKid(v,i)) draw(g,v->kids[i],a); g.SetClip(&keep); }
  if(v->fg) drawDrawable(g,v->fg,0,0,v->w,v->h,a);
  g.Restore(s); }


// ---------------- android.graphics.Canvas / Paint / Path / Rect for the menu's own drawing code ----------------
struct PathO: Obj{ G::GraphicsPath p; float lx=0,ly=0; bool open=false; };
inline G::Graphics* curG=nullptr; inline float curAlpha=1; inline std::vector<G::GraphicsState> canvasStack;
inline Val& pf(Obj* p,const char* n){ if(!p->extra) p->extra=new std::map<std::string,Val>; return (*p->extra)[n]; }
inline u32 pcolor(Obj* p){ return p&&p->extra&&p->extra->count("color")?(u32)asI((*p->extra)["color"]):0xFF000000; }
inline float pwidth(Obj* p){ return p&&p->extra&&p->extra->count("sw")?asF((*p->extra)["sw"]):0; }
inline int pstyle(Obj* p){ return p&&p->extra&&p->extra->count("style")?asI((*p->extra)["style"]):0; }
inline void paintShape(G::GraphicsPath& path,Obj* paint){ if(!curG) return; int st=pstyle(paint); u32 c=pcolor(paint);
  if(st!=1){ G::SolidBrush b(C(c,curAlpha)); curG->FillPath(&b,&path); } if(st!=0){ float pw=std::max(1.f,pwidth(paint)); G::Pen pen(C(c,curAlpha),pw); if(paint&&paint->extra&&paint->extra->count("dash")) if(Obj* e=(*paint->extra)["dash"].r) if(e->extra) if(auto x=dynamic_cast<Arr*>((*e->extra)["v"].r)) if(x->v.size()>=2){ std::vector<G::REAL> q; for(auto&f:x->v) q.push_back(std::max(0.05f,asF(f)/pw)); pen.SetDashPattern(q.data(),(int)q.size()); } curG->DrawPath(&pen,&path); } }
inline float rf(Obj* r,const char* n){ if(!r||!r->extra) return 0; auto it=r->extra->find(n); if(it==r->extra->end()) return 0; return r->k->name=="Landroid/graphics/Rect;"?(float)asI(it->second):asF(it->second); }
inline void installCanvas(VM& vm){
  dhost.textWidth=[](void* f,const std::u16string& s,float px){ return textWidth(f?(G::FontFamily*)f:defaultFamily(),0,px,s); };
  auto N=[&](const std::string&cls,const std::string&m,Native fn){ vm.natives[cls+"->"+m]=fn; };
  vm.nmake["Landroid/graphics/Path;"]=[]{ return new PathO; };
  const std::string RF="Landroid/graphics/RectF;", RC="Landroid/graphics/Rect;";
  N(RF,"<init>(FFFF)V",[](VM&,Args&a)->Val{ Obj* r=a.o(0); pf(r,"left")=a.v[1]; pf(r,"top")=a.v[2]; pf(r,"right")=a.v[3]; pf(r,"bottom")=a.v[4]; return Val(); });
  N(RF,"<init>()V",[](VM&,Args&a)->Val{ Obj* r=a.o(0); for(auto n:{"left","top","right","bottom"}) pf(r,n)=F(0); return Val(); });
  N(RF,"<init>(Landroid/graphics/Rect;)V",[](VM&,Args&a)->Val{ Obj* r=a.o(0); for(auto n:{"left","top","right","bottom"}) pf(r,n)=F(rf(a.o(1),n)); return Val(); });
  N(RF,"set(FFFF)V",[](VM&,Args&a)->Val{ Obj* r=a.o(0); pf(r,"left")=a.v[1]; pf(r,"top")=a.v[2]; pf(r,"right")=a.v[3]; pf(r,"bottom")=a.v[4]; return Val(); });
  N(RF,"width()F",[](VM&,Args&a)->Val{ return F(rf(a.o(0),"right")-rf(a.o(0),"left")); }); N(RF,"height()F",[](VM&,Args&a)->Val{ return F(rf(a.o(0),"bottom")-rf(a.o(0),"top")); });
  N(RF,"centerX()F",[](VM&,Args&a)->Val{ return F((rf(a.o(0),"right")+rf(a.o(0),"left"))/2); }); N(RF,"centerY()F",[](VM&,Args&a)->Val{ return F((rf(a.o(0),"bottom")+rf(a.o(0),"top"))/2); });
  N(RC,"<init>(IIII)V",[](VM&,Args&a)->Val{ Obj* r=a.o(0); pf(r,"left")=a.v[1]; pf(r,"top")=a.v[2]; pf(r,"right")=a.v[3]; pf(r,"bottom")=a.v[4]; return Val(); });
  N(RC,"<init>()V",[](VM&,Args&a)->Val{ Obj* r=a.o(0); for(auto n:{"left","top","right","bottom"}) pf(r,n)=I(0); return Val(); });
  N(RC,"set(IIII)V",[](VM&,Args&a)->Val{ Obj* r=a.o(0); pf(r,"left")=a.v[1]; pf(r,"top")=a.v[2]; pf(r,"right")=a.v[3]; pf(r,"bottom")=a.v[4]; return Val(); });
  N(RC,"width()I",[](VM&,Args&a)->Val{ return I((s32)(rf(a.o(0),"right")-rf(a.o(0),"left"))); }); N(RC,"height()I",[](VM&,Args&a)->Val{ return I((s32)(rf(a.o(0),"bottom")-rf(a.o(0),"top"))); });
  N(RC,"centerX()I",[](VM&,Args&a)->Val{ return I((s32)(rf(a.o(0),"right")+rf(a.o(0),"left"))/2); }); N(RC,"centerY()I",[](VM&,Args&a)->Val{ return I((s32)(rf(a.o(0),"bottom")+rf(a.o(0),"top"))/2); });
  const std::string PA="Landroid/graphics/Paint;";
  N(PA,"<init>()V",[](VM&,Args&a)->Val{ pf(a.o(0),"color")=I((s32)0xFF000000); return Val(); }); N(PA,"<init>(I)V",[](VM&,Args&a)->Val{ pf(a.o(0),"color")=I((s32)0xFF000000); return Val(); });
  N(PA,"<init>(Landroid/graphics/Paint;)V",[](VM&,Args&a)->Val{ if(a.o(1)&&a.o(1)->extra) a.o(0)->extra=new std::map<std::string,Val>(*a.o(1)->extra); return Val(); });
  N(PA,"setColor(I)V",[](VM&,Args&a)->Val{ pf(a.o(0),"color")=a.v[1]; return Val(); }); N(PA,"getColor()I",[](VM&,Args&a)->Val{ return I((s32)pcolor(a.o(0))); });
  N(PA,"setAlpha(I)V",[](VM&,Args&a)->Val{ u32 c=pcolor(a.o(0)); pf(a.o(0),"color")=I((s32)((c&0xFFFFFF)|((u32)(a.i(1)&255)<<24))); return Val(); });
  N(PA,"getAlpha()I",[](VM&,Args&a)->Val{ return I((s32)(pcolor(a.o(0))>>24)); });
  N(PA,"setStrokeWidth(F)V",[](VM&,Args&a)->Val{ pf(a.o(0),"sw")=a.v[1]; return Val(); }); N(PA,"getStrokeWidth()F",[](VM&,Args&a)->Val{ return F(pwidth(a.o(0))); });
  N(PA,"setStyle(Landroid/graphics/Paint$Style;)V",[](VM&vm,Args&a)->Val{ std::u16string n=a.o(1)&&a.o(1)->extra?vm.toStr((*a.o(1)->extra)["name"].r):u"FILL"; pf(a.o(0),"style")=I(n==u"STROKE"?1:n==u"FILL_AND_STROKE"?2:0); return Val(); });
  N(PA,"setTextSize(F)V",[](VM&,Args&a)->Val{ pf(a.o(0),"ts")=a.v[1]; return Val(); });
  N(PA,"getTextSize()F",[](VM&,Args&a)->Val{ Obj* p=a.o(0); if(p->extra&&p->extra->count("view")) if(auto v=V((*p->extra)["view"].r)) return F(v->textSize); return p->extra&&p->extra->count("ts")?(*p->extra)["ts"]:F(12); });
  N(PA,"setTypeface(Landroid/graphics/Typeface;)Landroid/graphics/Typeface;",[](VM&,Args&a)->Val{ pf(a.o(0),"face")=R(a.o(1)); return R(a.o(1)); });
  N(PA,"setTextAlign(Landroid/graphics/Paint$Align;)V",[](VM&vm,Args&a)->Val{ std::u16string n=a.o(1)&&a.o(1)->extra?vm.toStr((*a.o(1)->extra)["name"].r):u"LEFT"; pf(a.o(0),"align")=I(n==u"CENTER"?1:n==u"RIGHT"?2:0); return Val(); });
  N(PA,"measureText(Ljava/lang/String;)F",[](VM&vm,Args&a)->Val{ Obj* p=a.o(0); View* v=p->extra&&p->extra->count("view")?V((*p->extra)["view"].r):nullptr; float ts=v?v->textSize:p->extra&&p->extra->count("ts")?asF((*p->extra)["ts"]):12; Typeface* t=v?v->face:p->extra&&p->extra->count("face")?dynamic_cast<Typeface*>((*p->extra)["face"].r):nullptr; G::FontFamily* f=t&&t->font?(G::FontFamily*)t->font:defaultFamily(); return F(textWidth(f,0,ts,vm.toStr(a.o(1)))); });
  // the menu's number sliders ask for this to centre their text
  N(PA,"getFontMetrics()Landroid/graphics/Paint$FontMetrics;",[](VM&vm,Args&a)->Val{ Obj* p=a.o(0); View* v=p->extra&&p->extra->count("view")?V((*p->extra)["view"].r):nullptr; float ts=v?v->textSize:p->extra&&p->extra->count("ts")?asF((*p->extra)["ts"]):12; Typeface* t=v?v->face:p->extra&&p->extra->count("face")?dynamic_cast<Typeface*>((*p->extra)["face"].r):nullptr; G::FontFamily* f=t&&t->font?(G::FontFamily*)t->font:defaultFamily(); float em=std::max<float>(1,f->GetEmHeight(0)),up=f->GetCellAscent(0)/em*ts,dn=f->GetCellDescent(0)/em*ts; Obj* m=vm.newObj("Landroid/graphics/Paint$FontMetrics;"); pf(m,"top")=F(-up); pf(m,"ascent")=F(-up); pf(m,"descent")=F(dn); pf(m,"bottom")=F(dn); pf(m,"leading")=F(0); return R(m); });
  const std::string PT="Landroid/graphics/Path;"; auto P=[](Obj*o){ return (PathO*)o; };
  N(PT,"<init>()V",[](VM&,Args&)->Val{ return Val(); });
  N(PT,"moveTo(FF)V",[P](VM&,Args&a)->Val{ PathO* p=P(a.o(0)); p->p.StartFigure(); p->lx=a.f(1); p->ly=a.f(2); return Val(); });
  N(PT,"lineTo(FF)V",[P](VM&,Args&a)->Val{ PathO* p=P(a.o(0)); p->p.AddLine(p->lx,p->ly,a.f(1),a.f(2)); p->lx=a.f(1); p->ly=a.f(2); return Val(); });
  N(PT,"quadTo(FFFF)V",[P](VM&,Args&a)->Val{ PathO* p=P(a.o(0)); float cx=a.f(1),cy=a.f(2),x=a.f(3),y=a.f(4); p->p.AddBezier(p->lx,p->ly,p->lx+2.f/3*(cx-p->lx),p->ly+2.f/3*(cy-p->ly),x+2.f/3*(cx-x),y+2.f/3*(cy-y),x,y); p->lx=x; p->ly=y; return Val(); });
  N(PT,"cubicTo(FFFFFF)V",[P](VM&,Args&a)->Val{ PathO* p=P(a.o(0)); p->p.AddBezier(p->lx,p->ly,a.f(1),a.f(2),a.f(3),a.f(4),a.f(5),a.f(6)); p->lx=a.f(5); p->ly=a.f(6); return Val(); });
  N(PT,"close()V",[P](VM&,Args&a)->Val{ P(a.o(0))->p.CloseFigure(); return Val(); }); N(PT,"reset()V",[P](VM&,Args&a)->Val{ P(a.o(0))->p.Reset(); return Val(); }); N(PT,"rewind()V",[P](VM&,Args&a)->Val{ P(a.o(0))->p.Reset(); return Val(); });
  N(PT,"addRect(FFFFLandroid/graphics/Path$Direction;)V",[P](VM&,Args&a)->Val{ P(a.o(0))->p.AddRectangle(G::RectF(a.f(1),a.f(2),a.f(3)-a.f(1),a.f(4)-a.f(2))); return Val(); });
  N(PT,"addRoundRect(Landroid/graphics/RectF;FFLandroid/graphics/Path$Direction;)V",[P](VM&,Args&a)->Val{ Obj* r=a.o(1); float r4[4]={a.f(2),a.f(2),a.f(2),a.f(2)}; path(P(a.o(0))->p,rf(r,"left"),rf(r,"top"),rf(r,"right")-rf(r,"left"),rf(r,"bottom")-rf(r,"top"),r4); return Val(); });
  N(PT,"addRoundRect(Landroid/graphics/RectF;[FLandroid/graphics/Path$Direction;)V",[P](VM&,Args&a)->Val{ Obj* r=a.o(1); Arr* x=(Arr*)a.o(2); float r4[4]={0,0,0,0}; if(x&&x->v.size()>=8){ r4[0]=asF(x->v[0]); r4[1]=asF(x->v[2]); r4[2]=asF(x->v[4]); r4[3]=asF(x->v[6]); } path(P(a.o(0))->p,rf(r,"left"),rf(r,"top"),rf(r,"right")-rf(r,"left"),rf(r,"bottom")-rf(r,"top"),r4); return Val(); });
  N(PT,"addCircle(FFFLandroid/graphics/Path$Direction;)V",[P](VM&,Args&a)->Val{ float r=a.f(3); P(a.o(0))->p.AddEllipse(a.f(1)-r,a.f(2)-r,2*r,2*r); return Val(); });
  const std::string CV="Landroid/graphics/Canvas;";
  N(CV,"drawLine(FFFFLandroid/graphics/Paint;)V",[](VM&,Args&a)->Val{ if(!curG) return Val(); G::Pen pen(C(pcolor(a.o(5)),curAlpha),std::max(1.f,pwidth(a.o(5)))); curG->DrawLine(&pen,a.f(1),a.f(2),a.f(3),a.f(4)); return Val(); });
  auto rect=[](Obj* paint,float l,float t,float r,float b){ G::GraphicsPath p; p.AddRectangle(G::RectF(l,t,r-l,b-t)); paintShape(p,paint); };
  N(CV,"drawRect(FFFFLandroid/graphics/Paint;)V",[rect](VM&,Args&a)->Val{ rect(a.o(5),a.f(1),a.f(2),a.f(3),a.f(4)); return Val(); });
  N(CV,"drawRect(Landroid/graphics/RectF;Landroid/graphics/Paint;)V",[rect](VM&,Args&a)->Val{ Obj* r=a.o(1); rect(a.o(2),rf(r,"left"),rf(r,"top"),rf(r,"right"),rf(r,"bottom")); return Val(); });
  N(CV,"drawRect(Landroid/graphics/Rect;Landroid/graphics/Paint;)V",[rect](VM&,Args&a)->Val{ Obj* r=a.o(1); rect(a.o(2),rf(r,"left"),rf(r,"top"),rf(r,"right"),rf(r,"bottom")); return Val(); });
  N(CV,"drawRoundRect(Landroid/graphics/RectF;FFLandroid/graphics/Paint;)V",[](VM&,Args&a)->Val{ Obj* r=a.o(1); float r4[4]={a.f(2),a.f(2),a.f(2),a.f(2)}; G::GraphicsPath p; path(p,rf(r,"left"),rf(r,"top"),rf(r,"right")-rf(r,"left"),rf(r,"bottom")-rf(r,"top"),r4); paintShape(p,a.o(4)); return Val(); });
  N(CV,"drawRoundRect(FFFFFFLandroid/graphics/Paint;)V",[](VM&,Args&a)->Val{ float r4[4]={a.f(5),a.f(5),a.f(5),a.f(5)}; G::GraphicsPath p; path(p,a.f(1),a.f(2),a.f(3)-a.f(1),a.f(4)-a.f(2),r4); paintShape(p,a.o(7)); return Val(); });
  N(CV,"drawCircle(FFFLandroid/graphics/Paint;)V",[](VM&,Args&a)->Val{ float r=a.f(3); G::GraphicsPath p; p.AddEllipse(a.f(1)-r,a.f(2)-r,2*r,2*r); paintShape(p,a.o(4)); return Val(); });
  N(CV,"drawOval(Landroid/graphics/RectF;Landroid/graphics/Paint;)V",[](VM&,Args&a)->Val{ Obj* r=a.o(1); G::GraphicsPath p; p.AddEllipse(rf(r,"left"),rf(r,"top"),rf(r,"right")-rf(r,"left"),rf(r,"bottom")-rf(r,"top")); paintShape(p,a.o(2)); return Val(); });
  N(CV,"drawArc(Landroid/graphics/RectF;FFZLandroid/graphics/Paint;)V",[](VM&,Args&a)->Val{ if(!curG) return Val(); Obj* r=a.o(1); G::RectF rr(rf(r,"left"),rf(r,"top"),rf(r,"right")-rf(r,"left"),rf(r,"bottom")-rf(r,"top")); G::GraphicsPath p; if(a.z(4)) p.AddPie(rr,a.f(2),a.f(3)); else p.AddArc(rr,a.f(2),a.f(3)); if(!a.z(4)&&pstyle(a.o(5))==0){ G::Pen pen(C(pcolor(a.o(5)),curAlpha),std::max(1.f,pwidth(a.o(5)))); curG->DrawPath(&pen,&p); } else paintShape(p,a.o(5)); return Val(); });
  N(CV,"drawPath(Landroid/graphics/Path;Landroid/graphics/Paint;)V",[](VM&,Args&a)->Val{ if(auto p=dynamic_cast<PathO*>(a.o(1))) paintShape(p->p,a.o(2)); return Val(); });
  N(CV,"drawColor(I)V",[](VM&,Args&a)->Val{ if(curG){ G::SolidBrush b(C((u32)a.i(1),curAlpha)); curG->FillRectangle(&b,-1e5f,-1e5f,2e5f,2e5f); } return Val(); });
  N(CV,"drawText(Ljava/lang/String;FFLandroid/graphics/Paint;)V",[](VM&vm,Args&a)->Val{ if(!curG) return Val(); Obj* p=a.o(4); float ts=p&&p->extra&&p->extra->count("ts")?asF((*p->extra)["ts"]):12; Typeface* t=p&&p->extra&&p->extra->count("face")?dynamic_cast<Typeface*>((*p->extra)["face"].r):nullptr; G::FontFamily* f=t&&t->font?(G::FontFamily*)t->font:defaultFamily();
    std::u16string s=vm.toStr(a.o(1)); std::wstring w=WS(s); int al=p&&p->extra&&p->extra->count("align")?asI((*p->extra)["align"]):0; float x=a.f(2); float tw=textWidth(f,0,ts,s); if(al==1) x-=tw/2; else if(al==2) x-=tw;
    UINT16 em=f->GetEmHeight(0), asc=f->GetCellAscent(0); float y=a.f(3)-(em?ts*asc/em:ts*0.8f); G::Font fo(f,ts,0,G::UnitPixel); G::SolidBrush b(C(pcolor(p),curAlpha)); curG->DrawString(w.c_str(),(int)w.size(),&fo,G::PointF(x,y),&tfmt(),&b); return Val(); });
  auto bmp=[](Obj* b,float l,float t,float r,float bt){ if(!curG) return; Bitmap* bm=dynamic_cast<Bitmap*>(b); G::Image* im=bm?pic(bm->img):nullptr; if(!im) return; curG->DrawImage(im,G::RectF(l,t,r-l,bt-t)); };
  N(CV,"drawBitmap(Landroid/graphics/Bitmap;FFLandroid/graphics/Paint;)V",[bmp](VM&,Args&a)->Val{ Bitmap* bm=dynamic_cast<Bitmap*>(a.o(1)); if(bm) bmp(bm,a.f(2),a.f(3),a.f(2)+bm->w,a.f(3)+bm->h); return Val(); });
  N(CV,"drawBitmap(Landroid/graphics/Bitmap;Landroid/graphics/Rect;Landroid/graphics/RectF;Landroid/graphics/Paint;)V",[bmp](VM&,Args&a)->Val{ Obj* r=a.o(3); bmp(a.o(1),rf(r,"left"),rf(r,"top"),rf(r,"right"),rf(r,"bottom")); return Val(); });
  N(CV,"drawBitmap(Landroid/graphics/Bitmap;Landroid/graphics/Rect;Landroid/graphics/Rect;Landroid/graphics/Paint;)V",[bmp](VM&,Args&a)->Val{ Obj* r=a.o(3); bmp(a.o(1),rf(r,"left"),rf(r,"top"),rf(r,"right"),rf(r,"bottom")); return Val(); });
  N(CV,"save()I",[](VM&,Args&)->Val{ if(curG) canvasStack.push_back(curG->Save()); return I((s32)canvasStack.size()); });
  N(CV,"restore()V",[](VM&,Args&)->Val{ if(curG&&!canvasStack.empty()){ curG->Restore(canvasStack.back()); canvasStack.pop_back(); } return Val(); });
  N(CV,"translate(FF)V",[](VM&,Args&a)->Val{ if(curG) curG->TranslateTransform(a.f(1),a.f(2)); return Val(); });
  N(CV,"scale(FF)V",[](VM&,Args&a)->Val{ if(curG) curG->ScaleTransform(a.f(1),a.f(2)); return Val(); });
  N(CV,"rotate(F)V",[](VM&,Args&a)->Val{ if(curG) curG->RotateTransform(a.f(1)); return Val(); });
  N(CV,"clipRect(FFFF)Z",[](VM&,Args&a)->Val{ if(curG) curG->IntersectClip(G::RectF(a.f(1),a.f(2),a.f(3)-a.f(1),a.f(4)-a.f(2))); return Z(true); });
  N(CV,"clipRect(Landroid/graphics/RectF;)Z",[](VM&,Args&a)->Val{ Obj* r=a.o(1); if(curG) curG->IntersectClip(G::RectF(rf(r,"left"),rf(r,"top"),rf(r,"right")-rf(r,"left"),rf(r,"bottom")-rf(r,"top"))); return Z(true); });
  N(CV,"clipRect(Landroid/graphics/Rect;)Z",[](VM&,Args&a)->Val{ Obj* r=a.o(1); if(curG) curG->IntersectClip(G::RectF(rf(r,"left"),rf(r,"top"),rf(r,"right")-rf(r,"left"),rf(r,"bottom")-rf(r,"top"))); return Z(true); });
  N(CV,"clipPath(Landroid/graphics/Path;)Z",[](VM&,Args&a)->Val{ if(auto p=dynamic_cast<PathO*>(a.o(1))) if(curG) curG->SetClip(&p->p,G::CombineModeIntersect); return Z(true); });
  for(auto d:{"setPathEffect(Landroid/graphics/PathEffect;)Landroid/graphics/PathEffect;","setColorFilter(Landroid/graphics/ColorFilter;)Landroid/graphics/ColorFilter;","setMaskFilter(Landroid/graphics/MaskFilter;)Landroid/graphics/MaskFilter;","setXfermode(Landroid/graphics/Xfermode;)Landroid/graphics/Xfermode;"}) N(PA,d,[](VM&,Args&a)->Val{ return R(a.o(1)); });
  N("Landroid/graphics/DashPathEffect;","<init>([FF)V",[](VM&,Args&)->Val{ return Val(); });
}
inline Obj* canvasObj(){ static Obj* c=nullptr; if(!c) c=menuvm::vm->newObj("Landroid/graphics/Canvas;"); return c; }
inline Method* dexOverride(Klass* k,const std::string& key){ static std::map<std::pair<Klass*,std::string>,Method*> cache; auto ck=std::make_pair(k,key); auto it=cache.find(ck); if(it!=cache.end()) return it->second; Method* m=menuvm::vm->lookup(k,key); if(m&&(m->fn||!m->codeOff)) m=nullptr; return cache[ck]=m; }
inline bool customDraw(G::Graphics& g,Drawable* d,float x,float y,float w,float h,float alpha){ Method* m=dexOverride(d->k,"draw(Landroid/graphics/Canvas;)V"); if(!m) return false; d->bl=x; d->bt=y; d->br=x+w; d->bb=y+h;
  G::Graphics* was=curG; float wa=curAlpha; curG=&g; curAlpha=alpha; size_t depth=canvasStack.size(); G::GraphicsState st=g.Save(); menuvm::guard([&]{ Args q; q.v={R(d),R(canvasObj())}; menuvm::vm->invoke(m,q); }); while(canvasStack.size()>depth) canvasStack.pop_back(); g.Restore(st); curG=was; curAlpha=wa; return true; }
inline void viewOnDraw(G::Graphics& g,View* v,float alpha){ if(v->w!=v->lastW||v->h!=v->lastH){ if(Method* z=dexOverride(v->k,"onSizeChanged(IIII)V")) menuvm::guard([&]{ Args q; q.v={R(v),I((s32)v->w),I((s32)v->h),I((s32)std::max(0.f,v->lastW)),I((s32)std::max(0.f,v->lastH))}; menuvm::vm->invoke(z,q); }); v->lastW=v->w; v->lastH=v->h; }
  Method* m=dexOverride(v->k,"onDraw(Landroid/graphics/Canvas;)V"); if(!m) return;
  G::Graphics* was=curG; float wa=curAlpha; curG=&g; curAlpha=alpha; size_t depth=canvasStack.size(); G::GraphicsState st=g.Save(); menuvm::guard([&]{ Args q; q.v={R(v),R(canvasObj())}; menuvm::vm->invoke(m,q); }); while(canvasStack.size()>depth) canvasStack.pop_back(); g.Restore(st); curG=was; curAlpha=wa; }
// ---------------- dialogs (AlertDialog look) ----------------
struct DlgBox{ float x,y,w,h, itemY, itemH, btnY; std::vector<std::pair<int,G::RectF>> btns; };
inline float dlgScale(){ return dhost.density; }
inline DlgBox dialogBox(Dialog* d,float W,float H){ float dn=dlgScale(); DlgBox b; b.w=std::min(W*0.9f,std::max(280*dn,std::min(W*0.65f,560*dn))); float hTitle=d->title.empty()?0:64*dn, hMsg=0;
  if(!d->message.empty()){ View tmp; tmp.textSize=16*dn; tmp.color=0x8A000000; hMsg=lineH(defaultFamily(),0,tmp.textSize)*wrap(&tmp,d->message,b.w-48*dn).size()+24*dn; }
  b.itemH=48*dn; float hItems=d->items.size()*b.itemH; float hContent=0; if(d->content){ measure(d->content,spec(EX,b.w),spec(AT,H*0.7f)); hContent=d->content->mh; }
  bool btns=!d->posText.empty()||!d->negText.empty()||!d->neuText.empty(); float hBtn=btns?52*dn:8*dn;
  float maxH=H*0.9f; float body=hTitle+hMsg+hItems+hContent+hBtn; if(body>maxH){ float over=body-maxH; hItems=std::max(b.itemH*2,hItems-over); body=hTitle+hMsg+hItems+hContent+hBtn; }
  b.h=body; b.x=(W-b.w)/2; b.y=(H-b.h)/2; b.itemY=b.y+hTitle+hMsg; b.btnY=b.y+b.h-hBtn;
  if(d->content) layout(d->content,b.x,b.itemY+hItems,b.w,hContent);
  if(btns){ float bx=b.x+b.w-8*dn; auto add=[&](int which,const std::u16string& t){ if(t.empty()) return; View tmp; tmp.textSize=14*dn; float tw=textWidth(defaultFamily(),G::FontStyleBold,tmp.textSize,t)+32*dn; bx-=tw; b.btns.push_back({which,G::RectF(bx,b.btnY+8*dn,tw,36*dn)}); bx-=8*dn; };
    add(-1,d->posText); add(-2,d->negText); if(!d->neuText.empty()){ View tmp; float tw=textWidth(defaultFamily(),G::FontStyleBold,14*dn,d->neuText)+32*dn; b.btns.push_back({-3,G::RectF(b.x+8*dn,b.btnY+8*dn,tw,36*dn)}); } }
  return b; }
inline void drawDialog(G::Graphics& g,Dialog* d,float W,float H,float listScroll){ float dn=dlgScale(); G::SolidBrush dim(C(0x99000000)); g.FillRectangle(&dim,0.f,0.f,W,H); DlgBox b=dialogBox(d,W,H);
  G::GraphicsPath p; float r4[4]={2*dn,2*dn,2*dn,2*dn}; path(p,b.x,b.y,b.w,b.h,r4); G::SolidBrush white(C(0xFFFAFAFA)); g.FillPath(&white,&p);
  G::FontFamily* f=defaultFamily(); auto txt=[&](const std::u16string& s,float x,float y,float w,float h,float px,u32 col,int style,int align){ View tmp; tmp.text=s; tmp.textSize=px; tmp.color=col; tmp.single=true; tmp.gravity=(align==1?1:align==2?5:3)|0x10; tmp.faceStyle=style&1; tmp.w=w; tmp.h=h; G::GraphicsState st=g.Save(); g.TranslateTransform(x,y); drawText(g,&tmp,1); g.Restore(st); (void)f; };
  if(!d->title.empty()) txt(d->title,b.x+24*dn,b.y+18*dn,b.w-48*dn,32*dn,20*dn,0xDE000000,1,0);
  if(!d->message.empty()){ View tmp; tmp.text=d->message; tmp.textSize=16*dn; tmp.color=0x8A000000; tmp.gravity=0x33; tmp.w=b.w-48*dn; tmp.h=b.itemY-b.y-(d->title.empty()?24*dn:64*dn); G::GraphicsState st=g.Save(); g.TranslateTransform(b.x+24*dn,b.y+(d->title.empty()?24*dn:64*dn)); drawText(g,&tmp,1); g.Restore(st); }
  float listH=(d->content?d->content->y:b.btnY)-b.itemY; G::Region keep; g.GetClip(&keep); g.IntersectClip(G::RectF(b.x,b.itemY,b.w,listH));
  for(size_t i=0;i<d->items.size();i++){ float y=b.itemY+i*b.itemH-listScroll; if(y+b.itemH<b.itemY||y>b.itemY+listH) continue; float x=b.x+24*dn;
    if(!d->checks.empty()){ View cb; cb.kind=K_CHECK; cb.checked=d->checks[i]; cb.color=0xFF000000; cb.h=b.itemH; G::GraphicsState st=g.Save(); g.TranslateTransform(b.x+b.w-48*dn,y); drawCheck(g,&cb,1); g.Restore(st); }
    txt(d->items[i],x,y,b.w-48*dn-(d->checks.empty()?0:40*dn),b.itemH,16*dn,0xDE000000,0,0); }
  g.SetClip(&keep);
  if(d->content) draw(g,d->content,1);
  for(auto&bt:b.btns){ const std::u16string& t=bt.first==-1?d->posText:bt.first==-2?d->negText:d->neuText; std::u16string up=t; for(auto&c:up) c=(char16_t)towupper(c); txt(up,bt.second.X,bt.second.Y,bt.second.Width,bt.second.Height,14*dn,0xFF009688,1,1); } }

// ---------------- the screen: root view + dialogs ----------------
struct Screen{ View* root=nullptr; float W=0,H=0; float dlgScroll=0; };
inline Screen screen;
inline void relayout(){ if(!screen.root) return; measure(screen.root,spec(EX,screen.W),spec(EX,screen.H)); layout(screen.root,0,0,screen.W,screen.H); }
inline void paint(G::Graphics& g){ if(!screen.root) return; relayout(); draw(g,screen.root,1); for(Dialog* d:dialogs) if(d->showing) drawDialog(g,d,screen.W,screen.H,screen.dlgScroll); }

// ---------------- touch ----------------
inline void toLocal(View* v,float& x,float& y){ std::vector<View*> chain; for(View* p=v;p;p=p->parent) chain.push_back(p); for(size_t i=chain.size();i-->0;){ View* p=chain[i]; x-=p->x+p->tx; y-=p->y+p->ty; if(i>0){ x+=p->scrollX*(p->kind==K_HSCROLL); y+=p->scrollY*(p->kind==K_SCROLL||p->kind==K_LIST); } } }
inline void hitPath(View* v,float x,float y,std::vector<View*>& out){ if(v->vis!=0||!v->enabled&&false) return; float lx=x-v->x-v->tx, ly=y-v->y-v->ty; if(lx<0||ly<0||lx>=v->w||ly>=v->h) return; out.push_back(v);
  float cx=lx+v->scrollX*(v->kind==K_HSCROLL), cy=ly+v->scrollY*(v->kind==K_SCROLL||v->kind==K_LIST); for(size_t i=v->kids.size();i-->0;) if(shownKid(v,i)){ size_t before=out.size(); hitPath(v->kids[i],cx,cy,out); if(out.size()>before) return; } }
inline Obj* motion(int action,View* v,float sx,float sy){ VM& vm=*menuvm::vm; Obj* e=vm.newObj("Landroid/view/MotionEvent;"); e->extra=new std::map<std::string,Val>; float lx=sx,ly=sy; if(v) toLocal(v,lx,ly); (*e->extra)["action"]=I(action); (*e->extra)["x"]=F(lx); (*e->extra)["y"]=F(ly); (*e->extra)["rx"]=F(sx); (*e->extra)["ry"]=F(sy); return e; }
inline bool byListener=false;                                  // the last event was taken by the view's own touch code
inline bool deliverRaw(View* v,int action,float sx,float sy,float rx,float ry){ VM& vm=*menuvm::vm; Obj* e=motion(action,v,sx,sy); (*e->extra)["rx"]=F(rx); (*e->extra)["ry"]=F(ry); bool used=false; byListener=false;
  if(v->touch){ used=asI(vm.callVirtual(v->touch,"onTouch","(Landroid/view/View;Landroid/view/MotionEvent;)Z",{R(v),R(e)}))!=0; if(used){ byListener=true; return true; } }
  if(!v->enabled) return v->clickable||v->click;
  return asI(vm.callVirtual(v,"onTouchEvent","(Landroid/view/MotionEvent;)Z",{R(e)}))!=0; }
inline bool deliver(View* v,int action,float sx,float sy){ return deliverRaw(v,action,sx,sy,sx,sy); }
struct Touch{ View* row=nullptr; bool own=false,held=false; DWORD t0=0; View* target=nullptr; View* scroller=nullptr; float x0=0,y0=0,lastX=0,lastY=0,scroll0=0; bool dragging=false; int dlg=0; Dialog* d=nullptr; };
inline Touch touch;
inline View* scrollerFor(const std::vector<View*>& path){ for(size_t i=path.size();i-->0;) if(scrolls(path[i])) return path[i]; return nullptr; }
// the row of a list that was touched, unless something in it has its own click
inline View* rowOf(const std::vector<View*>& path){ for(size_t i=0;i+1<path.size();i++) if(path[i]->kind==K_LIST&&(path[i]->itemClick||path[i]->itemLong)) return path[i+1]; return nullptr; }
inline void rowEvent(View* row,bool isLong,bool& used){ View* list=row->parent; if(!list) return; Obj* pos=row->tags.count(-77)?row->tags[-77]:nullptr; s32 idx=pos?asI(((Box*)pos)->v):0; if(isLong){ if(list->itemLong) menuvm::guard([&]{ used=asI(menuvm::vm->callVirtual(list->itemLong,"onItemLongClick","(Landroid/widget/AdapterView;Landroid/view/View;IJ)Z",{R(list),R(row),I(idx),J(idx)}))!=0; }); } else if(list->itemClick){ used=true; menuvm::guard([&]{ menuvm::vm->callVirtual(list->itemClick,"onItemClick","(Landroid/widget/AdapterView;Landroid/view/View;IJ)V",{R(list),R(row),I(idx),J(idx)}); }); } }
inline void down(float x,float y){ touch=Touch(); touch.t0=GetTickCount(); touch.x0=touch.lastX=x; touch.y0=touch.lastY=y; Dialog* d=nullptr; for(Dialog* q:dialogs) if(q->showing) d=q;
  if(d){ touch.d=d; DlgBox b=dialogBox(d,screen.W,screen.H); if(d->content&&x>=d->content->x&&y>=d->content->y&&x<d->content->x+d->content->w&&y<d->content->y+d->content->h){ std::vector<View*> path; hitPath(d->content,x,y,path); menuvm::guard([&]{ for(size_t i=path.size();i-->0;) if(deliver(path[i],0,x,y)){ touch.target=path[i]; touch.own=byListener; break; } }); touch.row=rowOf(path); touch.scroller=scrollerFor(path); if(touch.scroller) touch.scroll0=touch.scroller->kind==K_HSCROLL?touch.scroller->scrollX:touch.scroller->scrollY; touch.dlg=2; return; }
    touch.dlg=1; touch.scroll0=screen.dlgScroll; return; }
  std::vector<View*> path; if(screen.root) hitPath(screen.root,x,y,path);
  menuvm::guard([&]{ for(size_t i=path.size();i-->0;) if(deliver(path[i],0,x,y)){ touch.target=path[i]; touch.own=byListener; break; } }); touch.row=rowOf(path);
  touch.scroller=scrollerFor(path); if(touch.scroller) touch.scroll0=touch.scroller->kind==K_HSCROLL?touch.scroller->scrollX:touch.scroller->scrollY; }
inline void move(float x,float y){ float dx=x-touch.x0, dy=y-touch.y0; touch.lastX=x; touch.lastY=y; float slop=8*dhost.density;
  if(touch.dlg==1){ if(fabsf(dy)>slop) touch.dragging=true; if(touch.dragging){ screen.dlgScroll=std::max(0.f,touch.scroll0-dy); } return; }
  if(touch.scroller&&!touch.dragging&&(touch.scroller->kind==K_HSCROLL?fabsf(dx):fabsf(dy))>slop&&touch.target!=touch.scroller){ touch.dragging=true; if(touch.target){ View* t=touch.target; menuvm::guard([&]{ deliver(t,3,x,y); }); t->pressed=false; touch.target=nullptr; } }
  if(touch.dragging&&touch.scroller){ if(touch.scroller->kind==K_HSCROLL) touch.scroller->scrollX=std::max(0.f,touch.scroll0-dx); else touch.scroller->scrollY=std::max(0.f,touch.scroll0-dy); return; }
  if(touch.target){ View* t=touch.target; menuvm::guard([&]{ deliver(t,2,x,y); }); } }
// held down for half a second without moving: Android's long press
inline bool holding(){ return touch.target&&!touch.own&&!touch.held&&!touch.dragging&&touch.dlg!=1&&GetTickCount()-touch.t0>=500&&fabsf(touch.lastX-touch.x0)<8*dhost.density&&fabsf(touch.lastY-touch.y0)<8*dhost.density; }
inline bool longPress(){ if(!holding()) return false; touch.held=true; View* t=touch.target; bool used=false; if(t->longClick) menuvm::guard([&]{ used=asI(menuvm::vm->callVirtual(t->longClick,"onLongClick","(Landroid/view/View;)Z",{R(t)}))!=0; }); else if(t->kind==K_LIST&&touch.row) rowEvent(touch.row,true,used); if(used){ t->pressed=false; touch.target=nullptr; touch.dragging=true; touch.scroller=nullptr; } return used; }
inline void up(float x,float y){
  if(touch.dlg==1&&touch.d&&!touch.dragging){ Dialog* d=touch.d; DlgBox b=dialogBox(d,screen.W,screen.H); VM& vm=*menuvm::vm; auto dismiss=[&]{ d->showing=false; dialogs.erase(std::remove(dialogs.begin(),dialogs.end(),d),dialogs.end()); screen.dlgScroll=0; };
    if(x<b.x||y<b.y||x>b.x+b.w||y>b.y+b.h){ if(d->cancelable) dismiss(); touch=Touch(); return; }
    for(auto&bt:b.btns) if(bt.second.Contains(x,y)){ Obj* l=bt.first==-1?d->posL:bt.first==-2?d->negL:d->neuL; int which=bt.first; View* own=d->btn[-1-which]; if(own&&own->click){ /* like on Android, a button with its own action leaves closing the box to that action */ menuvm::guard([&]{ vm.callVirtual(own->click,"onClick","(Landroid/view/View;)V",{R(own)}); }); touch=Touch(); return; } dismiss(); if(l) menuvm::guard([&]{ vm.callVirtual(l,"onClick","(Landroid/content/DialogInterface;I)V",{R(d),I(which)}); }); touch=Touch(); return; }
    float listBottom=d->content?d->content->y:b.btnY; if(y>=b.itemY&&y<listBottom){ int i=(int)((y-b.itemY+screen.dlgScroll)/b.itemH); if(i>=0&&i<(int)d->items.size()){
        if(!d->checks.empty()){ d->checks[i]=!d->checks[i]; if(auto arr=dynamic_cast<Arr*>(d->boolArr)) if(i<(int)arr->v.size()) arr->v[i]=Z(d->checks[i]); if(d->multiL){ bool c=d->checks[i]; menuvm::guard([&]{ vm.callVirtual(d->multiL,"onClick","(Landroid/content/DialogInterface;IZ)V",{R(d),I(i),Z(c)}); }); } }
        else { Obj* l=d->itemsL; dismiss(); if(l) menuvm::guard([&]{ vm.callVirtual(l,"onClick","(Landroid/content/DialogInterface;I)V",{R(d),I(i)}); }); } } }
    touch=Touch(); return; }
  if(touch.target&&!touch.dragging){ View* t=touch.target; menuvm::guard([&]{ deliver(t,1,x,y); });
    if(t->kind==K_EDIT||(t->parent&&false)) focusView=t; else if(focusView&&focusView!=t) focusView=nullptr;
    if(t->kind==K_LIST&&touch.row){ bool used=false; rowEvent(touch.row,false,used); touch=Touch(); return; }
    // list rows
    for(View* p=t;p;p=p->parent) if(p->parent&&p->parent->kind==K_LIST&&p->parent->itemClick){ View* list=p->parent; Obj* pos=p->tags.count(-77)?p->tags[-77]:nullptr; s32 idx=pos?asI(((Box*)pos)->v):0; menuvm::guard([&]{ menuvm::vm->callVirtual(list->itemClick,"onItemClick","(Landroid/widget/AdapterView;Landroid/view/View;IJ)V",{R(list),R(p),I(idx),J(idx)}); }); break; } }
  else if(!touch.target&&!touch.dragging){ std::vector<View*> path; if(screen.root) hitPath(screen.root,x,y,path); bool edit=false; for(View* v:path) if(v->kind==K_EDIT){ focusView=v; edit=true; } if(!edit) focusView=nullptr; }
  touch=Touch(); }
inline void wheel(float x,float y,float amount){ std::vector<View*> path; Dialog* d=nullptr; for(Dialog* q:dialogs) if(q->showing) d=q; if(d){ if(d->content) hitPath(d->content,x,y,path); if(path.empty()){ screen.dlgScroll=std::max(0.f,screen.dlgScroll-amount); return; } } else if(screen.root) hitPath(screen.root,x,y,path);
  View* s=scrollerFor(path); if(!s) return; if(s->kind==K_HSCROLL) s->scrollX=std::max(0.f,s->scrollX-amount); else s->scrollY=std::max(0.f,s->scrollY-amount); }
inline bool typing(){ return focusView&&focusView->kind==K_EDIT; }
inline void key(wchar_t c){ if(!typing()) return; if(c==8){ if(!focusView->text.empty()) focusView->text.pop_back(); } else if(c==13||c==27){ focusView=nullptr; } else if(c>=32) focusView->text+=(char16_t)c; }
}
#pragma pop_macro("D")
#pragma pop_macro("N")
