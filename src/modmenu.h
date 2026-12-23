#pragma once
// The modded APK's "12 SB MENU" (pers.shengsheng.windowmod, Java) rebuilt for the PC port, drawn the way the
// Android menu draws itself: the floating Joker icon, the "Initializing..." box, then the full-screen menu with
// the RYOJIN2K title, the main tabs, the sub-tabs and the pages. Sizes are the Java code's dp / px values,
// colours and texts are copied from it. Values are written where the Java menu writes them (game library + offset).
#include <windows.h>
#include <windowsx.h>
#include <string>
#include <vector>
#include <map>
#include <functional>
#include <cstdio>
#include <cmath>
namespace Gdiplus{ using std::min; using std::max; }
#include <gdiplus.h>
#include "modmenu_data.h"
#include "droidui.h"
#include "droidplug.h"
#include <thread>
#include <atomic>
#include <mutex>

namespace modmenu {
namespace G=Gdiplus; using std::wstring; using std::string;
inline unsigned char* base=nullptr; inline HWND owner=0;
inline G::FontFamily *pixel=nullptr,*mono=nullptr; inline G::PrivateFontCollection* fonts=nullptr; inline G::Bitmap* joker=nullptr;
inline std::vector<std::vector<unsigned char>> keep;           // font bytes must outlive the collection
inline float S=1.8f;                                          // window pixels per Android dp
inline float P(){ return S/2.75f; }                            // the Java code's raw px values (written for a ~2.75x phone)
inline float dp(float v){ return v*S; }
inline G::Color A(unsigned argb){ return G::Color((BYTE)(argb>>24),(BYTE)(argb>>16),(BYTE)(argb>>8),(BYTE)argb); }
inline wstring W(const string&s){ if(s.empty()) return L""; int n=MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,0,0); wstring w(n-1,0); MultiByteToWideChar(CP_UTF8,0,s.c_str(),-1,&w[0],n); return w; }
inline string U(const wstring&w){ if(w.empty()) return ""; int n=WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,0,0,0,0); string s(n-1,0); WideCharToMultiByte(CP_UTF8,0,w.c_str(),-1,&s[0],n,0,0); return s; }

// ---------------- memory, as the Java menu's AddrToolsE / set.mem do it ----------------
enum T{ TINT, TFLOAT, TBYTE, TQWORD };
inline unsigned char* LIB(){ return base; }
inline unsigned char* CD(){ return base+38584320; }            // set.lib_nba2k20_clean_opt_cd
inline unsigned char* BSS(){ return base+46415872; }           // set.lib_nba2k20_clean_opt_bss
inline unsigned char* MALLOC(){ unsigned long long p=*(unsigned long long*)(base+48364248); return p?(unsigned char*)(p+44-4084):nullptr; } // set.libc_malloc_FF4_3211608
inline bool ok(const void*a){ MEMORY_BASIC_INFORMATION m; return a&&VirtualQuery(a,&m,sizeof m)&&m.State==MEM_COMMIT&&(m.Protect&(PAGE_READWRITE|PAGE_EXECUTE_READWRITE|PAGE_WRITECOPY)); }
inline void put(const string&v,unsigned char*a,T t){ if(!ok(a)) { printf("[menu] address not writable\n"); return; } char*e; switch(t){ case TINT:{ long long x=strtoll(v.c_str(),&e,10); if(e==v.c_str()) return; *(int*)a=(int)x; break; } case TFLOAT:{ float x=strtof(v.c_str(),&e); if(e==v.c_str()) return; *(float*)a=x; break; } case TBYTE:{ *(signed char*)a=(signed char)strtol(v.c_str(),&e,10); break; } case TQWORD:{ *(long long*)a=strtoll(v.c_str(),&e,10); break; } } }
inline float getF(unsigned char*a){ return ok(a)?*(float*)a:0; }
struct Freeze{ unsigned char*a; T t; string v; }; inline std::vector<Freeze> frozen;   // FreezeThread: keeps writing the value
inline void freeze(const string&v,unsigned char*a,T t){ for(auto&f:frozen) if(f.a==a){ f.v=v; f.t=t; put(v,a,t); return; } frozen.push_back({a,t,v}); put(v,a,t); }
inline void unfreeze(unsigned char*a){ for(size_t i=0;i<frozen.size();i++) if(frozen[i].a==a){ frozen.erase(frozen.begin()+i); return; } }
// GGSAVE_ASSETS: a GameGuardian list from the APK's assets, "name|addr|type|value(hex)|..|perm|region|offset(hex)"
inline std::function<bool(const string&,std::vector<unsigned char>&)> asset;
inline bool ggsave(const string&name){ std::vector<unsigned char> b; if(!asset||!asset("assets/"+name,b)){ printf("[menu] asset %s missing\n",name.c_str()); return false; } string s(b.begin(),b.end()); size_t p=0; unsigned char*at=nullptr; int n=0;
  while(p<s.size()){ size_t e=s.find('\n',p); if(e==string::npos) e=s.size(); string line=s.substr(p,e-p); p=e+1; if(!line.empty()&&line.back()=='\r') line.pop_back(); std::vector<string> f; size_t q=0; for(;;){ size_t k=line.find('|',q); f.push_back(line.substr(q,k==string::npos?string::npos:k-q)); if(k==string::npos) break; q=k+1; } if(f.size()<11) continue;
    string ty=f[2]=="4"?"I":f[2]=="10"?"F":f[2]=="1"?"B":f[2]=="20"?"L":""; unsigned long long off=strtoull(f[10].c_str(),0,16); const string&perm=f[8],&reg=f[9];
    if(perm.find("r-xp")!=string::npos&&reg.find("libnba2k20_clean_opt.so")!=string::npos) at=LIB()+off;
    if(perm.find("rw-p")!=string::npos&&reg.find("libnba2k20_clean_opt.so")!=string::npos&&reg.find("bss")==string::npos) at=CD()+off;
    if(perm.find("rw-p")!=string::npos&&reg.find("libnba2k20_clean_opt.so")!=string::npos&&reg.find("bss")!=string::npos) at=BSS()+off;
    if(perm.find("rw-p")!=string::npos&&reg.find("[anon:libc_malloc]")!=string::npos) at=MALLOC()?MALLOC()+off:nullptr;
    if(!ok(at)) continue; unsigned long long v=strtoull(f[3].c_str(),0,16); if(ty=="B"){ *(unsigned char*)at=(unsigned char)v; at+=1; n++; } else if(ty=="I"||ty=="F"){ *(unsigned*)at=(unsigned)v; at+=4; n++; } }
  printf("[menu] %s: %d values written\n",name.c_str(),n); return true; }

// ---------------- toast (Library.Toast): pink-white-blue pill at the bottom ----------------
inline HWND toastWin=0; inline wstring toastA,toastB; inline DWORD toastUntil=0;
void toast(const string&title,const string&text);

// ---------------- the original menu code (MainWindow.intView from the APK) run by droidui ----------------
inline unsigned char* fmodBase=nullptr;
inline std::atomic<int> engine{0};                 // 0 not started, 1 starting, 2 ready, -1 failed (hand-made menu used)
inline std::mutex qmx; inline std::vector<std::pair<string,string>> toastQ; inline std::atomic<bool> closeQ{false}, redrawQ{false};
inline DWORD engineDrawn=0;
inline bool memOk(unsigned long long a,size_t n,bool write){ if(!a) return false; MEMORY_BASIC_INFORMATION m; unsigned long long end=a+n; for(unsigned long long p=a;p<end;){ if(!VirtualQuery((void*)p,&m,sizeof m)||m.State!=MEM_COMMIT) return false; DWORD pr=m.Protect&0xff; bool w=pr==PAGE_READWRITE||pr==PAGE_EXECUTE_READWRITE||pr==PAGE_WRITECOPY||pr==PAGE_EXECUTE_WRITECOPY; bool r=w||pr==PAGE_READONLY||pr==PAGE_EXECUTE_READ; if(write?!w:!r) return false; p=(unsigned long long)m.BaseAddress+m.RegionSize; } return true; }
void startEngine();

// ---------------- the view model: rows of a page, like GMLinearLayout ----------------
struct Item{ enum K{ TITLE, TBTN, EDIT } k; wstring text; string name; wstring edit; float x=0,w=0; std::function<void()> click; };
struct Row{ bool title=false, visible=true; std::vector<Item> items; std::function<void()> click; float y=0;
  Item* get(const string&n){ for(auto&i:items) if(i.name==n) return &i; return nullptr; }
  string txt(const string&n){ auto i=get(n); return i?U(i->edit):""; } };
struct Page{ string name; std::vector<Row*> rows; Row* head=nullptr; float scroll=0,height=0; };
inline Row* row(Page&p,const string&title,bool isTitle=false){ Row* r=new Row; r->title=isTitle; r->items.push_back({Item::TITLE,W(title),"title"}); p.rows.push_back(r); return r; }
inline Item& tbtn(Row*r,const string&t,const string&name){ r->items.push_back({Item::TBTN,W(t),name}); return r->items.back(); }
inline Item& edit(Row*r){ r->items.push_back({Item::EDIT,L"","edit box"}); return r->items.back(); }
inline bool isOn(Row*r,const char*n="switch"){ auto i=r->get(n); return i&&i->text.find(L"open")!=wstring::npos; }
inline void setSw(Row*r,bool on,const char*n="switch"){ if(auto i=r->get(n)) i->text=on?L"  open  ":L"  close  "; }
inline string titleOf(Row*r){ return U(r->items[0].text); }

// a pick list (AlertDialog with setItems + Cancel)
struct Choice{ string title; std::vector<string> items; std::function<void(int)> pick; };
inline Choice* dialog=nullptr;

// ---------------- main tabs and sub-tabs, as intView() builds them ----------------
struct Tab{ string name; std::vector<string> subs; bool noSubs=false; };
inline std::vector<Tab> tabs={
 {"home",{"Basic","Player image quality","Viewing function","career function","Team size","vintage floor","logo background","Restricted area color","Basic replacement","Basketball replacement","street shop copy","Other functions","Device information"}},
 {"Next era area",{"Scoreboard area","Floor reflective","floor texture","next era arena"}},
 {"Advanced features",{"ADVANCED 1","ADVANCED 2","ADVANCED 3","ADVANCED 4"}},
 {"attributes",{"Basic","Wear","Face pinching area","Players wear","sneaker replacement","Player Action Pack","Ability","orientation","badge"}},
 {"player enhancement module",{"Global inclination","personal preference"}},
 {"Wear DIY",{"Basic version","Advanced version"}},
 {"In-house color DIY",{},true},
 {"jersey replacement library",{"76ers","Bucks","Bulls","Cavs","Celtics","Clippers","Grizzlies","Hawks","Heat","Hornets","Jazz","Kings","Knicks","Lakers","Magic","Mavericks","Nets","Nuggets","Pacers","Pelicans","Pistons","Raptors","Rockets","Spurs","Suns","Thunder","Timberwolves","Trail Blazers","Warriors","Wizards"}},
 {"Archive management",{},true},
 {"addrPointer",{"Addr","script","Script Settings"}},
 {"settings",{},true},
 {"about",{},true}};
inline int listShown=0;              // which sub-tab list the second column shows (ViewFlipper child)
inline bool listVisible=true;
inline int tabSel=-1, subSel=-1;     // highlighted buttons (none until clicked, like the Java)
inline std::map<string,Page*> pages; inline Page* shown=nullptr;
inline Page home;

// ---------------- Home > Basic (Homepage.initView) ----------------
inline void buildHome(){
  Page&p=home; p.name="home/Basic"; p.head=new Row; p.head->title=true; p.head->items.push_back({Item::TITLE,L"Basic","title"});
  { Row*r=row(p,"Game defense button synchronization attack button position and size"); tbtn(r,"  correct  ","correct"); // Other.m80 / m81
    r->click=[r]{ toast("","<"+titleOf(r)+"> corrected"); const unsigned a[]={54667624,54667632,54667640},b[]={54667552,54667560,54667568},c[]={54667600,54667608,54667616},d[]={54667744,54667752,54667760},e[]={54667480,54667488,54667496},f[]={54667504,54667512,54667520},g[]={54667648,54667656,54667664},h[]={54667720,54667728,54667736};
      char s[40]; for(int i=0;i<3;i++) put("0",LIB()+h[i],TFLOAT); for(int i=0;i<3;i++){ snprintf(s,40,"%g",getF(LIB()+a[i])); put(s,LIB()+e[i],TFLOAT); snprintf(s,40,"%g",getF(LIB()+b[i])); put(s,LIB()+f[i],TFLOAT); snprintf(s,40,"%g",getF(LIB()+c[i])); put(s,LIB()+g[i],TFLOAT); } for(int i=0;i<3;i++){ snprintf(s,40,"%g",getF(LIB()+d[i])); put(s,LIB()+h[i],TFLOAT); } }; }
  { Row*r=row(p,"Professional control of the dribbling direction with the right joystick"); auto&b=tbtn(r,"  close  ","switch");
    b.click=[r]{ bool on=!isOn(r); setSw(r,on); if(ok(LIB()+62264684)) *(int*)(LIB()+62264684)=on?1:0; toast("",on?"<Professional control of right joystick dribbling direction> function is turned on":"<Professional control of right joystick dribbling direction> function is closed"); }; }
  { Row*r=row(p,"Multiplayer mode character control"); auto&b=tbtn(r,"  choose  ","Select button");
    b.click=[]{ static Choice c{"Select character control",{"No lock by default","point guard","shooting guard","small forward","power forward","center"},[](int i){ unsigned char*a=MALLOC()?MALLOC()+51867880:nullptr; static const char*say[]={"No lock by default","Point Guard","shooting guard","Small Forward","Power Forward","Center"};
        if(i==0){ unfreeze(a); if(a) put("0",a,TINT); } else if(a) freeze(std::to_string(i),a,TINT); toast("",string("Switched to: ")+say[i]); }}; dialog=&c; }; }
  { Row*r=row(p,"All League Shorts"); tbtn(r,"  replace  ","replace");   // Other.m78 / m79
    r->click=[r]{ auto b=r->get("replace"); bool rep=b->text==L"  replace  "; static const unsigned v1[]={7077987,7602287,6226024,6619250,7471220,6226031,6815859,7471215,7536756,6881326,6684774,0},v2[]={7077987,7602287,6226024,6815859,7471215,7536756,6881326,6684774,6488064,7274604,6815860,7471199};
      for(int i=0;i<12;i++) put(std::to_string((rep?v1:v2)[i]),LIB()+34083332+4*i,TINT); b->text=rep?L"  restore  ":L"  replace  "; toast("",rep?"<All League Shorts> replaced":"<All League Shorts> restored"); }; }
  auto sw2=[&](const string&t,unsigned off){ Row*r=row(p,t); tbtn(r,"  close  ","switch"); r->click=[r,off,t]{ bool on=!isOn(r); setSw(r,on); put(on?"1000":"0",LIB()+off,TFLOAT); toast("","<"+t+(on?"> turned on":"> turned off")); }; };
  sw2("Super high home shooting percentage",59225416); sw2("High away shooting percentage",59225420);
  row(p,"Device information & real-time frame rate",true);
  { Row*r=row(p,"Device information & real-time frame rate display"); tbtn(r,"  close  ","switch"); r->click=[r]{ bool on=!isOn(r); setSw(r,on); extern void fpsOverlay(bool); fpsOverlay(on); }; }
  row(p,"Audience function",true);
  { Row*r=row(p,"Pink Audience--Outside Opening"); auto&b=tbtn(r,"  close  ","switch"); b.click=[r]{ bool on=!isOn(r); setSw(r,on); ggsave(on?"Audience Color/Pink Audience":"Audience Color/Pink Audience Closed"); toast("",on?"<Pink Audience> function is turned on":"<Pink Audience> function is closed"); }; }
  { Row*r=row(p,"Audience volume--By2K Adu"); edit(r); auto&b=tbtn(r,"  Change  ","Change"); b.click=[r]{ string v=r->txt("edit box"); put(v,CD()+2983936,TFLOAT); toast("","<Audience volume> changed to: "+v); }; }
  { Row*r=row(p,"Number of viewers--By2K Adu"); edit(r); auto&b=tbtn(r,"  Change  ","Change"); b.click=[r]{ string v=r->txt("edit box"); put(v,LIB()+59263148,TFLOAT); toast("","<number of viewers> changes to: "+v); }; }
  { Row*r=row(p,"Audience size"); edit(r); auto&b=tbtn(r,"  Change  ","Change"); b.click=[r]{ string v=r->txt("edit box"); for(unsigned o:AUDIENCE_SIZE) put(v,CD()+o,TFLOAT); toast("","<audience size> changed to: "+v); }; }
  row(p,"Earn VC coins in street shops",true);
  { Row*r=row(p,"Street Store Brush VC"); tbtn(r,"  close  ","switch"); r->click=[r]{ bool on=!isOn(r); setSw(r,on); static const int a[]={-1000,-10000,-100000,-1000000},b[]={1000,2500,4500,6000}; for(int i=0;i<4;i++) put(std::to_string((on?a:b)[i]),LIB()+45220640+4*i,TINT); toast("",on?"<Street Store Brush VC> Street shop currency farming has been started":"<Street Store Brush VC> Street shops closed"); }; }
  { Row*r=row(p,"Street Store Gift Pack Price"); edit(r); auto&b=tbtn(r,"  change  ","Change"); b.click=[r]{ string v=r->txt("edit box"); for(int i=0;i<4;i++) put(v,LIB()+45220640+4*i,TINT); toast("","<Street Store Gift Pack Price>change to"+v); }; }
  row(p,"Self-create player function",true);
  { Row*r=row(p,"Self built name replacement"); edit(r); static unsigned part=0;
    auto&s=tbtn(r,"  set  ","set up"); s.click=[]{ static Choice c{"Please select",{"surname","name"},[](int i){ part=i==0?170750348:170750322; toast("Selected",i==0?"<surname>":"<name>"); }}; dialog=&c; toast("","Please select the part of your name you want to edit"); };
    auto&b=tbtn(r,"  replace  ","replace"); b.click=[r]{ wstring v=r->get("edit box")->edit; if(v.size()>12){ toast("","<Self built name replacement> up to 12 characters"); return; } if(!part||!MALLOC()){ toast("","Please select the part of your name you want to edit"); return; }
      unsigned char*a=MALLOC()+part; if(!ok(a)) return; unsigned short*w=(unsigned short*)a; for(size_t i=0;i<v.size();i++) w[i]=v[i]; w[v.size()]=0; toast("","<Self built name replacement> replaced with "+U(v)); }; }
  { Row*r=row(p,"Self-created player tattoo--enter 0-37 (27-37 is a hidden style)"); edit(r); auto&b=tbtn(r,"  replace  ","replace");
    b.click=[r]{ string v=r->txt("edit box"); if(v.empty()){ toast("","Please enter a number between 0-37"); return; } char*e; long i=strtol(v.c_str(),&e,10); if(*e){ toast("","Please enter a valid number"); return; } if(i<0||i>37){ toast("","Please enter a number between 0-37 (27-37 is a hidden style)"); return; }
      put(std::to_string(i),LIB()+48398984,TINT); toast("","Custom player tattoos have been replaced with: "+std::to_string(i)+(i>=27?" (hidden style)":"")); }; }
  row(p,"Career/Sweep the streets and change sides for the audience (first release WEEWEB)",true);
  { Row*r=row(p,"Career/Sweep the streets, switch sides for the audience (home)"); tbtn(r,"  close  ","switch"); r->click=[r]{ bool on=!isOn(r); ggsave(on?"Advanced Features/Home Page":"Advanced Features/Home Close"); setSw(r,on); toast("",on?"<Switch sides to the audience (home)> turned on":"<Switch sides to the audience (home)> turned off"); }; }
  { Row*r=row(p,"Career/Sweep the streets, switch sides for the audience (away)"); tbtn(r,"  close  ","switch"); r->click=[r]{ bool on=!isOn(r); bool okk=ggsave(on?"Premium Features/Away":"Advanced Features/Away Closed"); setSw(r,on); if(!okk) toast("","Exception: asset not found"); else toast("",on?"<Switch sides to the audience (away)> turned on":"<Switch sides to the audience (away)> turned off"); }; }
  row(p,"100% hit rate",true);
  auto hit=[&](const string&t,unsigned off){ Row*r=row(p,t); tbtn(r,"  close  ","switch"); auto saved=std::make_shared<float>(0); r->click=[r,off,t,saved]{ bool on=!isOn(r); unsigned char*a=LIB()+off; if(on){ *saved=getF(a); freeze("1000",a,TFLOAT); } else { unfreeze(a); char s[40]; snprintf(s,40,"%g",*saved); put(s,a,TFLOAT); } setSw(r,on); toast("","<"+t+(on?"> turned on":"> turned off")); }; };
  hit("home field goal percentage",59225416); hit("away hit rate",59225420);
  row(p,"Street home and away score - not very practical but can be used to score points",true);
  auto score=[&](const string&t,unsigned off){ Row*r=row(p,t); edit(r); auto&b=tbtn(r,"  Change  ","Change"); b.click=[r,off,t]{ string v=r->txt("edit box"); put(v,LIB()+off,TINT); toast("","<"+t+"> changed to: "+v); }; };
  score("street home score",59001624); score("street away score",59002888);
  row(p,"One-click replacement of all alliance logos",true);
  const char* logos[][2]={{"All league normal logos","All alliance normal logo"},{"All-league digital logo","all alliance digital logo"},{"Hidden special logo for the whole alliance","hide special logo in all alliances"},{"All-league 2013 logo","all league 2013 logo"},{"All-league retro logo","All-league retro logo"},{"All-league personalized logo1","all alliance personalized logo1"},{"All-league personalized logo2","all alliance personalized logo2"},{"All-league personalized logo3","all alliance personalized logo3"},{"All-league personalized logo4","all alliance personalized logo4"}};
  for(auto&l:logos){ Row*r=row(p,l[0]); string t=l[0],a=string("Logo function/")+l[1]; auto&b=tbtn(r,"  replace  ","replace"); b.click=[t,a]{ ggsave(a); toast("","\xE2\x9C\x93 <"+t+"> has been replaced"); }; }
}

// ---------------- drawing ----------------
inline void rrect(G::GraphicsPath&p,float x,float y,float w,float h,float r){ r=std::min(r,std::min(w,h)/2); if(r<=0.5f){ p.AddRectangle(G::RectF(x,y,w,h)); return; } float d=2*r; p.AddArc(x,y,d,d,180,90); p.AddArc(x+w-d,y,d,d,270,90); p.AddArc(x+w-d,y+h-d,d,d,0,90); p.AddArc(x,y+h-d,d,d,90,90); p.CloseFigure(); }
inline void fillR(G::Graphics&g,const G::Brush&b,float x,float y,float w,float h,float r){ G::GraphicsPath p; rrect(p,x,y,w,h,r); g.FillPath(&b,&p); }
inline G::FontFamily* fam(){ return pixel?pixel:(G::FontFamily*)G::FontFamily::GenericSansSerif(); }
inline float textW(G::Graphics&g,const wstring&t,float sp,G::FontFamily*f=nullptr){ if(t.empty()) return 0; G::Font fo(f?f:fam(),dp(sp),G::FontStyleRegular,G::UnitPixel); G::RectF r; G::StringFormat sf(G::StringFormat::GenericTypographic()); sf.SetFormatFlags(sf.GetFormatFlags()|G::StringFormatFlagsMeasureTrailingSpaces); g.MeasureString(t.c_str(),-1,&fo,G::PointF(0,0),&sf,&r); return r.Width; }
inline void text(G::Graphics&g,const wstring&t,float x,float y,float w,float h,float sp,G::Color c,int align=0,G::FontFamily*f=nullptr,int style=0){ G::Font fo(f?f:fam(),dp(sp),style,G::UnitPixel); G::SolidBrush b(c); G::StringFormat sf(G::StringFormat::GenericTypographic()); sf.SetAlignment(align==0?G::StringAlignmentNear:align==1?G::StringAlignmentCenter:G::StringAlignmentFar); sf.SetLineAlignment(G::StringAlignmentCenter); sf.SetFormatFlags(sf.GetFormatFlags()|G::StringFormatFlagsNoWrap|G::StringFormatFlagsMeasureTrailingSpaces); sf.SetTrimming(G::StringTrimmingNone); G::Region keepClip; g.GetClip(&keepClip); g.SetClip(G::RectF(x,y,w,h),G::CombineModeIntersect); g.DrawString(t.c_str(),-1,&fo,G::RectF(x,y,align==0?w+dp(40):w,h),&sf,&b); g.SetClip(&keepClip); }

struct Surface{ HDC dc=0; HBITMAP bm=0; void* bits=nullptr; int w=0,h=0;
  void size(int W,int H){ if(W==w&&H==h&&dc) return; if(dc){ DeleteDC(dc); DeleteObject(bm); } BITMAPINFO bi{}; bi.bmiHeader.biSize=sizeof bi.bmiHeader; bi.bmiHeader.biWidth=W; bi.bmiHeader.biHeight=-H; bi.bmiHeader.biPlanes=1; bi.bmiHeader.biBitCount=32; HDC s=GetDC(0); bm=CreateDIBSection(s,&bi,DIB_RGB_COLORS,&bits,0,0); dc=CreateCompatibleDC(s); ReleaseDC(0,s); SelectObject(dc,bm); w=W; h=H; }
  void show(HWND h_,int x,int y,BYTE alpha=255){ POINT src{0,0},dst{x,y}; SIZE sz{w,h}; BLENDFUNCTION bf{AC_SRC_OVER,0,alpha,AC_SRC_ALPHA}; UpdateLayeredWindow(h_,0,&dst,&sz,dc,&src,0,&bf,ULW_ALPHA); } };
inline G::Bitmap* canvas(Surface&s){ memset(s.bits,0,(size_t)s.w*s.h*4); return new G::Bitmap(s.w,s.h,s.w*4,PixelFormat32bppPARGB,(BYTE*)s.bits); }
inline void setup(G::Graphics&g){ g.SetSmoothingMode(G::SmoothingModeAntiAlias); g.SetTextRenderingHint(G::TextRenderingHintAntiAlias); g.SetPixelOffsetMode(G::PixelOffsetModeHalf); g.SetInterpolationMode(G::InterpolationModeHighQualityBicubic); }

inline RECT client(){ RECT r; GetClientRect(owner,&r); POINT o{0,0}; ClientToScreen(owner,&o); OffsetRect(&r,o.x,o.y); return r; }
inline void rescale(){ RECT r=client(); S=std::max(0.8f,(r.bottom-r.top)/392.7f); }

// ---------------- the floating icon (GMService: Joker image, 60dp, drag to move, tap to open) ----------------
inline HWND icon=0; inline Surface iconS; inline POINT iconAt{-1,-1}; inline bool dragging=false, moved=false; inline POINT downAt, iconDown;
void openMenu();
inline void drawIcon(){ int n=(int)dp(60); iconS.size(n,n); G::Bitmap* b=canvas(iconS); { G::Graphics g(b); setup(g); if(joker) g.DrawImage(joker,G::RectF(0,0,(float)n,(float)n)); else { G::SolidBrush y(A(0xFFFFFF00)); g.FillRectangle(&y,0,0,n,n); } } delete b; iconS.show(icon,iconAt.x,iconAt.y); }
inline LRESULT CALLBACK iconProc(HWND h,UINT m,WPARAM w,LPARAM l){
  switch(m){
    case WM_LBUTTONDOWN: SetCapture(h); dragging=true; moved=false; GetCursorPos(&downAt); iconDown=iconAt; return 0;
    case WM_MOUSEMOVE: if(dragging){ POINT c; GetCursorPos(&c); if(abs(c.x-downAt.x)+abs(c.y-downAt.y)>4) moved=true; if(moved){ iconAt={iconDown.x+c.x-downAt.x,iconDown.y+c.y-downAt.y}; SetWindowPos(h,0,iconAt.x,iconAt.y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE); } } return 0;
    case WM_LBUTTONUP: if(dragging){ ReleaseCapture(); dragging=false; if(!moved) openMenu(); } return 0;
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
  } return DefWindowProcW(h,m,w,l); }

// ---------------- the start-up box (MainWindow.内置窗口): 800x600 px, runs once ----------------
inline HWND splash=0; inline Surface splashS; inline DWORD splashT0=0; inline bool started=false, splashDone=false; inline DWORD doneAt=0;
inline void drawSplash(){ float p=P(); int W_=(int)(800*p),H_=(int)(600*p); splashS.size(W_,H_); G::Bitmap* bm=canvas(splashS);
  { G::Graphics g(bm); setup(g); G::FontFamily ui(L"Microsoft YaHei UI");
    G::LinearGradientBrush bg(G::PointF(0,0),G::PointF(0,(float)H_),A(0x90AD5BFF),A(0x90CCCCCC)); G::Color cs[4]={A(0x90AD5BFF),A(0x90FF99FF),A(0x906666FF),A(0x90CCCCCC)}; G::REAL ps[4]={0,1/3.f,2/3.f,1}; bg.SetInterpolationColors(cs,ps,4);
    fillR(g,bg,1,1,W_-2.f,H_-2.f,25*p); { G::GraphicsPath gp; rrect(gp,1,1,W_-2.f,H_-2.f,25*p); G::Pen pen(A(0xFFFFFFFF),2*p); g.DrawPath(&pen,&gp); }
    float y=40*p, img=120*p; if(joker) g.DrawImage(joker,G::RectF((W_-img)/2,y,img,img)); y+=img+25*p;
    float h1=27*S*1.35f; text(g,L"NBA2K27",2*p,y+2*p,(float)W_,h1,27,A(0xAA000000),1,&ui,G::FontStyleBold); text(g,L"NBA2K27",0,y,(float)W_,h1,27,A(0xFFFFFFFF),1,&ui,G::FontStyleBold); y+=h1+5*p;
    float h2=18*S*1.35f; text(g,L"12 SB MENU",0,y,(float)W_,h2,18,A(0xCC00FFFF),1,&ui); y+=h2+20*p;
    G::SolidBrush line(A(0xFFF8AED1)); g.FillRectangle(&line,(W_-300*p)/2,y,300*p,2*p); y+=2*p+30*p;
    DWORD t=GetTickCount()-splashT0; int i=std::min(100,(int)(t/120)*5); const wchar_t* says[]={L"Initializing...",L"Load configuration file...",L"Connect to game services...",L"Prepare interface components...",L"Plug-in initialization successful!"};
    float h3=16*S*1.35f; if(splashDone) text(g,L"\x2713\x52A0\x8F7D\x5B8C\x6210!",0,y,(float)W_,h3,16,A(0xFF4CD964),1,&ui); else text(g,says[std::min(i/20,4)],0,y,(float)W_,h3,16,A(0xFF000000),1,&ui); y+=h3+30*p;
    unsigned seg[4]={0xFFFFCCFF,0xFFFFCCCC,0xFFCCFFFF,0xFFCCFFCC}; float sx=(W_-550*p)/2, sw=(550*p-15*p)/4; int lit=i/25, fill=(i%25)*4;
    for(int k=0;k<4;k++){ float x=sx+k*(sw+5*p); if(splashDone){ G::SolidBrush b(A(0xFF4CD964)); fillR(g,b,x,y,sw,30*p,8*p); } else if(k<lit){ G::SolidBrush b(A(seg[k])); fillR(g,b,x,y,sw,30*p,8*p); } else if(k==lit&&fill>0){ G::SolidBrush b(A(seg[k])); g.SetClip(G::RectF(x,y,sw*fill/100.f,30*p)); fillR(g,b,x,y,sw,30*p,8*p); g.ResetClip(); } }
    y+=60*p+25*p; if(!splashDone){ float c=25*p, cx=W_/2.f; G::Pen sp_(A(0xFF4A90E2),4*p); sp_.SetStartCap(G::LineCapRound); sp_.SetEndCap(G::LineCapRound); float a0=(t%1333)*360/1333.f; g.DrawArc(&sp_,cx-c+3*p,y+3*p,2*c-6*p,2*c-6*p,a0,270); } }
  delete bm; RECT r=client(); splashS.show(splash,(r.left+r.right-W_)/2,(r.top+r.bottom-H_)/2); }

// ---------------- the menu (MainWindow.intView + MyDialogFragment, full screen) ----------------
inline HWND menu=0; inline Surface menuS; inline bool full=true; inline DWORD openedAt=0, typeStart=0; inline bool firstOpen=true;
inline float scrollTabs=0, scrollSubs=0; inline Item* focus=nullptr; inline Row* focusRow=nullptr;
struct Hit{ int kind=0; int idx=-1; Row* row=nullptr; Item* item=nullptr; }; // 1 tab,2 sub,3 row,4 close,5 size,6 dialog item,7 dialog cancel,8 outside dialog
inline int pressKind=0, pressIdx=-1; inline Row* pressRow=nullptr; inline Item* pressItem=nullptr; inline POINT pressAt; inline bool scrolling=false; inline float scrollFrom=0; inline int scrollWhich=0;
inline RECT menuRect(){ RECT r=client(); if(full) return r; int w=(int)dp(599),h=(int)dp(300); int cx=(r.left+r.right)/2,cy=(r.top+r.bottom)/2; return {cx-w/2,cy-h/2,cx-w/2+w,cy-h/2+h}; }
struct Layout{ float W,H,LW,top, tabX,tabW,tabY,tabH, subX,subW,subY,subH, pageX,pageW,pageY,pageH; };
inline Layout layout(){ RECT r=menuRect(); Layout L; L.W=(float)(r.right-r.left); L.H=(float)(r.bottom-r.top); L.LW=L.W-dp(25); L.top=dp(20);
  L.tabX=0; L.tabW=dp(90); L.tabY=L.top; L.tabH=L.H-L.top-dp(25);
  L.subX=dp(94); L.subW=dp(79); L.subY=L.top; L.subH=L.H-L.top;
  float x=dp(94)+(listVisible?dp(79):0)+(full?dp(80):0); L.pageX=x; L.pageW=L.LW-x; L.pageY=L.top; L.pageH=L.H-L.top; return L; }
inline float ease(float t){ return 1-powf(1-std::min(1.f,std::max(0.f,t)),3); }
inline wstring titleText(){ static const wstring t=L"MOD MENU EDITION BY RYOJIN2K"; if(!typeStart) return L""; DWORD e=GetTickCount()-typeStart; return t.substr(0,std::min<size_t>(t.size(),e/150+1)); }
inline void button(G::Graphics&g,float x,float y,float w,float h,const wstring&t,unsigned fill,bool pressed){ G::SolidBrush b(A(pressed?0xFFEF9A9A:fill)); fillR(g,b,x,y,w,h,20*P()); text(g,t,x+dp(2),y,w-dp(2),h,13,A(0xFFFFFFFF),0); }
inline void layoutPage(G::Graphics&g,Page&p,float w){ float y=0; for(Row*r:p.rows){ if(!r->visible) continue; r->y=y; float fixed=0; for(auto&i:r->items) if(i.k==Item::TBTN){ i.w=textW(g,i.text,13); fixed+=i.w; } else if(i.k==Item::EDIT){ i.w=dp(70); fixed+=i.w; }
    float x=0; for(auto&i:r->items){ if(i.k==Item::TITLE) i.w=std::max(0.f,w-fixed); i.x=x; x+=i.w; } y+=dp(25)+dp(2); } p.height=y; }
inline void drawRow(G::Graphics&g,Row*r,float x,float y,float w,bool pressedRow){ G::SolidBrush bg(A(r->title?0x4EFFFFFF:0xBA000000)); fillR(g,bg,x,y,w,dp(25),15*P());
  for(auto&i:r->items){ float ix=x+i.x; if(i.k==Item::TITLE) text(g,i.text,ix,y,i.w,dp(25),13,A(0xFFFFFFFF),0);
    else if(i.k==Item::TBTN){ bool pr=pressItem==&i; text(g,i.text,ix,y,i.w,dp(25),13,A(pr?0xFFEF9A9A:0xFFFFFFFF),1); }
    else { G::GraphicsPath gp; rrect(gp,ix,y,i.w,dp(25),10*P()); G::Pen pen(A(0x4EFFFFFF),std::max(1.f,dp(.5f))); g.DrawPath(&pen,&gp); bool f=focus==&i; wstring s=i.edit; if(s.empty()&&!f) text(g,L"input..",ix+dp(3),y+dp(1),i.w-dp(6),dp(24),13,A(0xFFFFFFFF),0); else { text(g,s,ix+dp(3),y+dp(1),i.w-dp(6),dp(24),13,A(0xFFFFFFFF),0); if(f&&(GetTickCount()/500)%2==0){ float cw=std::min(textW(g,s,13),i.w-dp(7)); G::SolidBrush c(A(0xFFFFFFFF)); g.FillRectangle(&c,ix+dp(3)+cw+1,y+dp(5),std::max(1.f,dp(1)),dp(16)); } } } }
  (void)pressedRow; }
inline void drawEngine(){ RECT mr=menuRect(); float W_=(float)(mr.right-mr.left),H_=(float)(mr.bottom-mr.top); menuS.size((int)W_,(int)H_); G::Bitmap* bm=canvas(menuS); float k=P();
  droidui::screen.root=menuvm::root; droidui::screen.W=W_/k; droidui::screen.H=H_/k;
  { G::Graphics g(bm); setup(g); g.ScaleTransform(k,k); droidui::paint(g); }
  delete bm; engineDrawn=GetTickCount(); BYTE al=(BYTE)(255*std::min(1.f,(GetTickCount()-openedAt)/300.f)); menuS.show(menu,mr.left,mr.top,al); }
inline void drawMenu(){ if(engine==2){ drawEngine(); return; } RECT mr=menuRect(); Layout L=layout(); menuS.size((int)L.W,(int)L.H); G::Bitmap* bm=canvas(menuS);
  { G::Graphics g(bm); setup(g); float t=(GetTickCount()-openedAt)/1.f;
    // f9 background: left-to-right gradient, 25px corners
    G::LinearGradientBrush bg(G::PointF(0,0),G::PointF(L.W,0),A(0x300000FF),A(0x30FF00D9)); G::Color cs[4]={A(0x300000FF),A(0x309D00FF),A(0x30FF00D9),A(0x30FF00D9)}; G::REAL ps[4]={0,1/3.f,2/3.f,1}; bg.SetInterpolationColors(cs,ps,4); fillR(g,bg,0,0,L.W,L.H,25*P());
    // right column: close cross, enlarge / restore
    { G::Pen pen(A(0xFFFFFFFF),3*P()); float s=dp(25),pad=dp(13)/2; float x=L.LW; g.DrawLine(&pen,x+pad,pad,x+s-pad,s-pad); g.DrawLine(&pen,x+s-pad,pad,x+pad,s-pad); float y=s;
      if(full){ float r3=dp(3); G::GraphicsPath a; g.DrawRectangle(&pen,x+pad,y+pad+r3,s-2*pad-r3,s-2*pad-r3); g.DrawLine(&pen,x+pad+r3,y+pad,x+s-pad,y+pad); g.DrawLine(&pen,x+s-pad,y+pad,x+s-pad,y+s-pad-r3); } else g.DrawRectangle(&pen,x+pad,y+pad,s-2*pad,s-2*pad); }
    // title bar: #C9000000, 15px corners, a 100dp x 1.2dp white line bottom-left, the typewriter title with its gradient and glow
    { G::SolidBrush b(A(0xC9000000)); fillR(g,b,0,0,L.LW,L.top,15*P()); G::SolidBrush wl(A(0xFFFFFFFF)); g.FillRectangle(&wl,0.f,L.top-dp(1.2f),dp(100),dp(1.2f));
      wstring tt=titleText(); if(!tt.empty()){ float tw=textW(g,L"MOD MENU EDITION BY RYOJIN2K",12), x0=(L.LW-tw)/2; float sh=(GetTickCount()%4000)/4000.f*tw*2;
        for(int k=3;k>=1;k--){ G::SolidBrush gl(G::Color((BYTE)(40/k),255,255,255)); G::Font fo(fam(),dp(12),0,G::UnitPixel); G::StringFormat sf(G::StringFormat::GenericTypographic()); sf.SetLineAlignment(G::StringAlignmentCenter); for(int d=0;d<4;d++){ float ox=(d==0?k:d==1?-k:0)*1.2f,oy=(d==2?k:d==3?-k:0)*1.2f; g.DrawString(tt.c_str(),-1,&fo,G::RectF(x0+ox,oy,L.LW,L.top),&sf,&gl); } }
        G::LinearGradientBrush gb(G::PointF(x0-sh,0),G::PointF(x0+tw-sh,0),A(0xFFA042FF),A(0xFF5BFFAD)); G::Color c8[6]={A(0xFFA042FF),A(0xFFA042FF),A(0xFFFF6BFF),A(0xFFFF1E8E),A(0xFF4CFFFF),A(0xFF5BFFAD)}; G::REAL p8[6]={0,.3f,.45f,.6f,.8f,1}; gb.SetInterpolationColors(c8,p8,6); gb.SetWrapMode(G::WrapModeTileFlipX);
        G::Font fo(fam(),dp(12),0,G::UnitPixel); G::StringFormat sf(G::StringFormat::GenericTypographic()); sf.SetLineAlignment(G::StringAlignmentCenter); g.DrawString(tt.c_str(),-1,&fo,G::RectF(x0,0,L.LW,L.top),&sf,&gb); } }
    // main tabs column (slides in from the left on first open)
    float slide=firstOpen?0:0; (void)slide; float a1=ease((t-300)/400.f), ox1=-200*P()*(1-a1), a2=ease((t-300)/400.f), ox2=200*P()*(1-a2);
    { G::Region old; g.GetClip(&old); g.SetClip(G::RectF(L.tabX,L.tabY,L.tabW+dp(4),L.tabH)); float y=L.tabY-scrollTabs; for(int i=0;i<(int)tabs.size();i++){ unsigned c=tabSel==i?0x70B266FF:0xBA000000; button(g,L.tabX+ox1,y,L.tabW,dp(30),W(tabs[i].name),c,pressKind==1&&pressIdx==i); y+=dp(32); } g.SetClip(&old); }
    text(g,L"RYOJIN",dp(8)+dp(3),L.H-dp(25),dp(90),dp(25),9,A(0xFFFFFFFF),0,mono?mono:nullptr);
    // sub-tab column
    if(listVisible){ G::Region old; g.GetClip(&old); g.SetClip(G::RectF(L.subX,L.subY,L.subW,L.subH)); float y=L.subY-scrollSubs; auto&subs=tabs[listShown].subs; for(int i=0;i<(int)subs.size();i++){ unsigned c=subSel==i?0x70FF56AA:0xBA000000; button(g,L.subX+ox2,y,L.subW,dp(25),W(subs[i]),c,pressKind==2&&pressIdx==i); y+=dp(27); } g.SetClip(&old); }
    // the page
    if(shown){ Page&p=*shown; float y=L.pageY; if(p.head){ layoutPage(g,p,L.pageW); p.head->items[0].x=0; p.head->items[0].w=L.pageW; drawRow(g,p.head,L.pageX,y,L.pageW,false); y+=dp(27); } else layoutPage(g,p,L.pageW);
      G::Region old; g.GetClip(&old); g.SetClip(G::RectF(L.pageX,y,L.pageW,L.H-y)); float maxs=std::max(0.f,p.height-(L.H-y)); p.scroll=std::min(std::max(0.f,p.scroll),maxs);
      for(Row*r:p.rows) if(r->visible){ float ry=y+r->y-p.scroll; if(ry>L.H||ry+dp(25)<y) continue; drawRow(g,r,L.pageX,ry,L.pageW,pressRow==r); } g.SetClip(&old); }
    // pick-list dialog (AlertDialog, device-default light theme)
    if(dialog){ G::SolidBrush dim(A(0x99000000)); g.FillRectangle(&dim,0.f,0.f,L.W,L.H); float w=dp(280),ih=std::min(dp(48),(L.H-dp(20)-dp(116))/dialog->items.size()),h=dp(64)+ih*dialog->items.size()+dp(52); float x=(L.W-w)/2,y=(L.H-h)/2; G::SolidBrush wb(A(0xFFFAFAFA)); fillR(g,wb,x,y,w,h,dp(2));
      G::FontFamily ui(L"Segoe UI"); text(g,W(dialog->title),x+dp(24),y+dp(16),w-dp(48),dp(32),20,A(0xDE000000),0,&ui,G::FontStyleBold);
      for(size_t i=0;i<dialog->items.size();i++){ float iy=y+dp(64)+i*ih; if(pressKind==6&&pressIdx==(int)i){ G::SolidBrush hl(A(0x1F000000)); g.FillRectangle(&hl,x,iy,w,ih); } text(g,W(dialog->items[i]),x+dp(24),iy,w-dp(48),ih,16,A(0xDE000000),0,&ui); }
      text(g,L"CANCEL",x,y+h-dp(52),w-dp(24),dp(52),14,A(0xFF009688),2,&ui,G::FontStyleBold); } }
  delete bm; BYTE al=(BYTE)(255*std::min(1.f,(GetTickCount()-openedAt)/300.f)); menuS.show(menu,mr.left,mr.top,al); }

inline Hit hitTest(int px,int py){ Layout L=layout(); Hit h; float x=(float)px,y=(float)py;
  if(dialog){ float w=dp(280),ih=std::min(dp(48),(L.H-dp(20)-dp(116))/dialog->items.size()),hh=dp(64)+ih*dialog->items.size()+dp(52); float dx=(L.W-w)/2,dy=(L.H-hh)/2; if(x<dx||x>dx+w||y<dy||y>dy+hh){ h.kind=8; return h; } if(y>dy+hh-dp(52)){ h.kind=7; return h; } int i=(int)((y-dy-dp(64))/ih); if(y>=dy+dp(64)&&i>=0&&i<(int)dialog->items.size()){ h.kind=6; h.idx=i; } return h; }
  if(x>=L.LW){ if(y<dp(25)) h.kind=4; else if(y<dp(50)) h.kind=5; return h; }
  if(x>=L.tabX&&x<L.tabX+L.tabW&&y>=L.tabY&&y<L.tabY+L.tabH){ float yy=y-L.tabY+scrollTabs; int i=(int)(yy/dp(32)); if(i>=0&&i<(int)tabs.size()&&yy-i*dp(32)<dp(30)){ h.kind=1; h.idx=i; } return h; }
  if(listVisible&&x>=L.subX&&x<L.subX+L.subW&&y>=L.subY){ float yy=y-L.subY+scrollSubs; int i=(int)(yy/dp(27)); if(i>=0&&i<(int)tabs[listShown].subs.size()&&yy-i*dp(27)<dp(25)){ h.kind=2; h.idx=i; } return h; }
  if(shown&&x>=L.pageX){ float top=L.pageY+(shown->head?dp(27):0); if(y<top) return h; for(Row*r:shown->rows) if(r->visible){ float ry=top+r->y-shown->scroll; if(y>=ry&&y<ry+dp(25)){ h.kind=3; h.row=r; for(auto&i:r->items) if(x>=L.pageX+i.x&&x<L.pageX+i.x+i.w&&(i.click||i.k==Item::EDIT)) h.item=&i; return h; } } }
  return h; }
inline void selectTab(int i){ tabSel=i; printf("[menu] tab %s\n",tabs[i].name.c_str()); auto&t=tabs[i]; if(t.name=="Archive management"){ toast("","Archive management is not rebuilt yet"); return; }
  listVisible=!t.noSubs; if(!t.noSubs){ listShown=i; scrollSubs=0; } subSel=-1; if(t.noSubs){ static std::map<string,Page*> solo; Page*&p=solo[t.name]; if(!p){ p=new Page; p->name=t.name; p->head=new Row; p->head->title=true; p->head->items.push_back({Item::TITLE,W(t.name),"title"}); Row*r=new Row; r->items.push_back({Item::TITLE,L"This page is not rebuilt for PC yet","title"}); p->rows.push_back(r); } shown=p; } }
inline void selectSub(int i){ subSel=i; printf("[menu] sub-tab %s\n",tabs[listShown].subs[i].c_str()); string key=tabs[listShown].name+"/"+tabs[listShown].subs[i]; if(key=="home/Basic"){ shown=&home; return; } Page*&p=pages[key]; if(!p){ p=new Page; p->name=key; p->head=new Row; p->head->title=true; p->head->items.push_back({Item::TITLE,W(tabs[listShown].subs[i]),"title"}); Row*r=new Row; r->items.push_back({Item::TITLE,L"This page is not rebuilt for PC yet","title"}); p->rows.push_back(r); } shown=p; }
void toggle();
inline void closeMenu(){ focus=nullptr; dialog=nullptr; droid::focusView=nullptr; ShowWindow(menu,SW_HIDE); if(owner) SetForegroundWindow(owner); }
inline LRESULT engineProc(HWND h,UINT m,WPARAM w,LPARAM l){ float k=P(); auto X=[&]{ return GET_X_LPARAM(l)/k; }; auto Y=[&]{ return GET_Y_LPARAM(l)/k; };
  switch(m){
    case WM_LBUTTONDOWN: SetCapture(h); droidui::down(X(),Y()); drawMenu(); return 0;
    case WM_MOUSEMOVE: if(GetCapture()==h){ droidui::move(X(),Y()); if(GetTickCount()-engineDrawn>=16) drawMenu(); } return 0;
    case WM_LBUTTONUP: ReleaseCapture(); droidui::up(X(),Y()); droid::runTasks(*menuvm::vm); drawMenu(); return 0;
    case WM_MOUSEWHEEL:{ POINT c{GET_X_LPARAM(l),GET_Y_LPARAM(l)}; ScreenToClient(h,&c); droidui::wheel(c.x/k,c.y/k,GET_WHEEL_DELTA_WPARAM(w)/120.f*110*droid::dhost.density); drawMenu(); return 0; }
    case WM_CHAR: if(droidui::typing()){ droidui::key((wchar_t)w); drawMenu(); } return 0;
    case WM_KEYDOWN: if(w==VK_F1){ toggle(); return 0; } if(w==VK_ESCAPE){ for(size_t i=droid::dialogs.size();i-->0;) if(droid::dialogs[i]->showing&&droid::dialogs[i]->cancelable){ droid::dialogs[i]->showing=false; droid::dialogs.erase(droid::dialogs.begin()+i); drawMenu(); return 0; } if(droidui::typing()){ droid::focusView=nullptr; drawMenu(); return 0; } closeMenu(); return 0; } if(w==VK_F1){ closeMenu(); return 0; } return 0;
    case WM_CLOSE: closeMenu(); return 0; }
  return DefWindowProcW(h,m,w,l); }
inline LRESULT CALLBACK menuProc(HWND h,UINT m,WPARAM w,LPARAM l){
  if(engine==2) return engineProc(h,m,w,l);
  switch(m){
    case WM_LBUTTONDOWN:{ SetCapture(h); pressAt={GET_X_LPARAM(l),GET_Y_LPARAM(l)}; Hit t=hitTest(pressAt.x,pressAt.y); pressKind=t.kind; pressIdx=t.idx; pressRow=t.row; pressItem=t.item; scrolling=false; Layout L=layout();
      scrollWhich=t.kind==1?1:t.kind==2?2:t.kind==3||(pressAt.x>=L.pageX)?3:0; scrollFrom=scrollWhich==1?scrollTabs:scrollWhich==2?scrollSubs:shown?shown->scroll:0; drawMenu(); return 0; }
    case WM_MOUSEMOVE: if(GetCapture()==h&&scrollWhich&&!dialog){ int dy=GET_Y_LPARAM(l)-pressAt.y; if(abs(dy)>dp(8)) scrolling=true; if(scrolling){ pressKind=0; pressItem=nullptr; pressRow=nullptr; float v=scrollFrom-dy; Layout L=layout(); if(scrollWhich==1) scrollTabs=std::min(std::max(0.f,v),std::max(0.f,tabs.size()*dp(32)-L.tabH)); else if(scrollWhich==2) scrollSubs=std::min(std::max(0.f,v),std::max(0.f,tabs[listShown].subs.size()*dp(27)-L.subH)); else if(shown) shown->scroll=v; drawMenu(); } } return 0;
    case WM_LBUTTONUP:{ ReleaseCapture(); if(!scrolling){ Hit t=hitTest(GET_X_LPARAM(l),GET_Y_LPARAM(l)); if(t.kind==pressKind&&t.idx==pressIdx&&t.row==pressRow){
        if(t.kind!=3||!t.item||t.item->k!=Item::EDIT) focus=nullptr;
        switch(t.kind){ case 1: selectTab(t.idx); break; case 2: selectSub(t.idx); break; case 4: closeMenu(); return 0; case 5: full=!full; break;
          case 3: if(t.item&&t.item->k==Item::EDIT){ focus=t.item; focusRow=t.row; } else if(t.item&&t.item->click) t.item->click(); else if(t.row->click) t.row->click(); break;
          case 6:{ auto d=dialog; dialog=nullptr; d->pick(t.idx); break; } case 7: case 8: dialog=nullptr; break; } } }
      pressKind=0; pressItem=nullptr; pressRow=nullptr; scrolling=false; drawMenu(); return 0; }
    case WM_MOUSEWHEEL:{ POINT c{GET_X_LPARAM(l),GET_Y_LPARAM(l)}; ScreenToClient(h,&c); Layout L=layout(); float d=-GET_WHEEL_DELTA_WPARAM(w)/120.f*dp(27)*2;
      if(c.x<L.subX) scrollTabs=std::min(std::max(0.f,scrollTabs+d),std::max(0.f,tabs.size()*dp(32)-L.tabH)); else if(listVisible&&c.x<L.subX+L.subW) scrollSubs=std::min(std::max(0.f,scrollSubs+d),std::max(0.f,tabs[listShown].subs.size()*dp(27)-L.subH)); else if(shown) shown->scroll+=d; drawMenu(); return 0; }
    case WM_CHAR: if(focus){ if(w==8){ if(!focus->edit.empty()) focus->edit.pop_back(); } else if(w==13||w==27) focus=nullptr; else if(w>=32) focus->edit+=(wchar_t)w; drawMenu(); } return 0;
    case WM_KEYDOWN: if(w==VK_F1){ toggle(); return 0; } if(w==VK_ESCAPE&&!focus&&!dialog){ closeMenu(); return 0; } if(w==VK_ESCAPE&&dialog){ dialog=nullptr; drawMenu(); } return 0;
    case WM_TIMER: drawMenu(); return 0;
    case WM_CLOSE: closeMenu(); return 0;
  } return DefWindowProcW(h,m,w,l); }

// ---------------- toast and the frame-rate box ----------------
inline Surface toastS;
inline void drawToast(){ HDC s=GetDC(0); G::Graphics m(s); G::FontFamily ui(L"Microsoft YaHei UI"); float wa=toastA.empty()?0:textW(m,toastA,14,&ui)+dp(6), wb=textW(m,toastB,14,&ui); ReleaseDC(0,s);
  float w=wa+wb+dp(10)+2, h=14*S*1.4f+dp(10); toastS.size((int)w+2,(int)h+2); G::Bitmap* bm=canvas(toastS);
  { G::Graphics g(bm); setup(g); G::LinearGradientBrush b(G::PointF(0,0),G::PointF(0,h),A(0xFFFF80AB),A(0xFF4176FF)); G::Color cs[3]={A(0xFFFF80AB),A(0xFFFFFFFF),A(0xFF4176FF)}; G::REAL ps[3]={0,.5f,1}; b.SetInterpolationColors(cs,ps,3); fillR(g,b,1,1,w,h,dp(20)); G::GraphicsPath gp; rrect(gp,1,1,w,h,dp(20)); G::Pen pen(A(0xFFE8E8E8),1); g.DrawPath(&pen,&gp);
    if(!toastA.empty()) text(g,toastA,1+dp(5),1,wa,h,14,A(0xFF999999),0,&ui); text(g,toastB,1+dp(5)+wa,1,wb+2,h,14,A(0xFF333333),0,&ui); }
  delete bm; RECT r=client(); toastS.show(toastWin,(r.left+r.right-toastS.w)/2,r.bottom-(int)dp(10)-toastS.h); }
inline void toast(const string&a,const string&b){ toastA=W(a); toastB=W(b); toastUntil=GetTickCount()+2000; if(toastWin){ drawToast(); ShowWindow(toastWin,SW_SHOWNOACTIVATE); SetWindowPos(toastWin,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE); } printf("[menu] %s %s\n",a.c_str(),b.c_str()); }
inline HWND fpsWin=0; inline Surface fpsS; inline double fpsNow=0; inline int frames=0; inline DWORD fpsT=0;
inline void drawFps(){ G::FontFamily ui(L"Microsoft YaHei UI"); wchar_t a[40],b[40],c[40]; swprintf(a,40,L"\x5E27\x7387:%.0f",fpsNow); SYSTEM_POWER_STATUS ps; GetSystemPowerStatus(&ps); int bat=ps.BatteryLifePercent<=100?ps.BatteryLifePercent:100; swprintf(b,40,L"\x7535\x91CF: %d%%",bat); SYSTEMTIME st; GetLocalTime(&st); swprintf(c,40,L"\x65F6\x95F4: %02d:%02d",st.wHour,st.wMinute);
  HDC s=GetDC(0); G::Graphics m(s); float pad=15*P(), wa=textW(m,a,14,&ui),wb=textW(m,b,14,&ui),wc=textW(m,c,14,&ui); ReleaseDC(0,s); float gap=24*P(); float w=pad*2+wa+gap+wb+gap+wc, h=pad*2+14*S*1.35f;
  fpsS.size((int)w,(int)h); G::Bitmap* bm=canvas(fpsS); { G::Graphics g(bm); setup(g); G::SolidBrush bg(A(0xCC000000)); g.FillRectangle(&bg,0.f,0.f,w,h); unsigned col=fpsNow>=50?0xFF00FF00:fpsNow>=30?0xFFFFFF00:0xFFFF0000; float x=pad; text(g,a,x,pad,wa+2,h-2*pad,14,A(col),0,&ui); x+=wa+gap; text(g,b,x,pad,wb+2,h-2*pad,14,A(0xFFFFFFFF),0,&ui); x+=wb+gap; text(g,c,x,pad,wc+2,h-2*pad,14,A(0xFFFFFFFF),0,&ui); }
  delete bm; RECT r=client(); fpsS.show(fpsWin,r.left,r.top); }
inline void fpsOverlay(bool on){ if(!fpsWin) return; if(on){ drawFps(); ShowWindow(fpsWin,SW_SHOWNOACTIVATE); } else ShowWindow(fpsWin,SW_HIDE); }

// ---------------- start-up and per-frame work ----------------
inline HWND layered(WNDPROC p,const wchar_t*cls){ WNDCLASSW k{}; k.lpfnWndProc=p; k.hInstance=GetModuleHandleW(0); k.lpszClassName=cls; k.hCursor=LoadCursor(0,IDC_ARROW); RegisterClassW(&k); return CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW,cls,L"",WS_POPUP,0,0,1,1,owner,0,k.hInstance,0); }
inline LRESULT CALLBACK passive(HWND h,UINT m,WPARAM w,LPARAM l){ if(m==WM_MOUSEACTIVATE) return MA_NOACTIVATE; if(m==WM_NCHITTEST) return HTTRANSPARENT; return DefWindowProcW(h,m,w,l); }
inline void openMenu(){ if(!started){ started=true; startEngine(); splashT0=GetTickCount(); ShowWindow(splash,SW_SHOWNOACTIVATE); SetWindowPos(splash,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE); drawSplash(); return; } if(!splashDone) return; rescale(); openedAt=GetTickCount(); ShowWindow(menu,SW_SHOW); SetWindowPos(menu,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE); SetForegroundWindow(menu); SetFocus(menu); drawMenu(); }
// F1 shows or hides the floating icon (hidden when the game starts); hiding it also closes the menu
inline bool iconOn=false;
inline void toggle(){ if(!icon) return; iconOn=!iconOn; if(iconOn){ ShowWindow(icon,SW_SHOWNOACTIVATE); SetWindowPos(icon,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE); } else { if(menu&&IsWindowVisible(menu)) closeMenu(); ShowWindow(icon,SW_HIDE); } }
// test builds only (MENU_SHOT=folder): saves the menu's own pictures, never the screen
inline void saveSurface(Surface&S_,const char*name){ static const char* dir=getenv("MENU_SHOT"); if(!dir||!S_.bits) return; char p[600]; snprintf(p,600,"%s/%s.bmp",dir,name); FILE*f=fopen(p,"wb"); if(!f) return; int w=S_.w,h=S_.h; BITMAPINFOHEADER bh{sizeof bh,w,-h,1,32}; BITMAPFILEHEADER fh{0x4D42,(DWORD)(54+w*h*4),0,0,54}; fwrite(&fh,14,1,f); fwrite(&bh,40,1,f);
  std::vector<unsigned> px((size_t)w*h); memcpy(px.data(),S_.bits,px.size()*4); for(auto&c:px){ unsigned a=c>>24; unsigned r=(c>>16&255)+(255-a)*40/255, g=(c>>8&255)+(255-a)*40/255, b=(c&255)+(255-a)*48/255; c=0xFF000000|std::min(255u,r)<<16|std::min(255u,g)<<8|std::min(255u,b); } fwrite(px.data(),px.size()*4,1,f); fclose(f); }
struct FloatWin{ HWND h=0; Surface s; int px=0,py=0; bool shown=false; };
inline void debugShot(){ static const char* dir=getenv("MENU_SHOT"); static DWORD next=0; static int n=0; if(!dir) return; DWORD now=GetTickCount(); if(!next) next=now+2000; if(now<next) return; next=now+1500; char nm[40];
  if(splash&&IsWindowVisible(splash)){ snprintf(nm,40,"splash%02d",n); saveSurface(splashS,nm); } if(menu&&IsWindowVisible(menu)){ snprintf(nm,40,"menu%02d",n); saveSurface(menuS,nm); } if(toastWin&&IsWindowVisible(toastWin)){ snprintf(nm,40,"toast%02d",n); saveSurface(toastS,nm); } { int k=0; for(auto*w:droidplug::wins) if(w->host){ snprintf(nm,40,"float%d_%02d",k++,n); saveSurface(((FloatWin*)w->host)->s,nm); } } n++; }
// ---------------- the menu's floating windows (frame-rate box, scoreboard, logos) ----------------
inline float FS(){ RECT r=client(); return std::max(1.f,(float)(r.bottom-r.top))/droid::dhost.screenH; }
inline LRESULT CALLBACK floatProc(HWND h,UINT m,WPARAM w,LPARAM l){ auto win=(droidplug::Win*)GetWindowLongPtrW(h,GWLP_USERDATA); auto at=[&](float&x,float&y){ POINT p; GetCursorPos(&p); RECT r=client(); float k=FS(); x=(p.x-r.left)/k; y=(p.y-r.top)/k; }; float x,y;
  switch(m){ case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_LBUTTONDOWN: if(win&&!win->gone){ SetCapture(h); at(x,y); droidplug::winDown(win,x,y); } return 0; case WM_MOUSEMOVE: if(GetCapture()==h){ at(x,y); droidplug::winMove(x,y,2); } return 0; case WM_LBUTTONUP: if(GetCapture()==h){ ReleaseCapture(); at(x,y); droidplug::winMove(x,y,1); } return 0; }
  return DefWindowProcW(h,m,w,l); }
inline void drawFloats(){ using namespace droidplug; for(size_t i=0;i<wins.size();){ Win* w=wins[i]; auto f=(FloatWin*)w->host; if(w->gone){ if(f){ SetWindowLongPtrW(f->h,GWLP_USERDATA,0); DestroyWindow(f->h); if(f->s.dc){ DeleteDC(f->s.dc); DeleteObject(f->s.bm); } delete f; } if(winTouch==w) winTouch=nullptr; wins.erase(wins.begin()+i); delete w; continue; } i++;
    RECT r=client(); float k=FS(); if(r.right-r.left<16||r.bottom-r.top<16) continue; place(w,(r.right-r.left)/k,(float)droid::dhost.screenH); int W_=(int)ceilf(w->sw*k),H_=(int)ceilf(w->sh*k); if(W_<1||H_<1) continue; W_=std::min(W_,4096); H_=std::min(H_,4096);
    if(!f){ f=new FloatWin; f->h=layered(floatProc,L"nba2k20menuFloat"); SetWindowLongPtrW(f->h,GWLP_USERDATA,(LONG_PTR)w); w->host=f; } int px=r.left+(int)lroundf(w->x*k),py=r.top+(int)lroundf(w->y*k); u64 h=14695981039346656037ull; treeHash(w->v,h); mixf(h,k);
    if(h!=w->hash||!f->shown){ w->hash=h; f->s.size(W_,H_); G::Bitmap* bm=canvas(f->s); { G::Graphics g(bm); setup(g); g.ScaleTransform(k,k); droidui::draw(g,w->v,1); } delete bm; f->s.show(f->h,px,py); } else if(px!=f->px||py!=f->py) SetWindowPos(f->h,0,px,py,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE);
    f->px=px; f->py=py; if(!f->shown){ f->shown=true; bool m=menu&&IsWindowVisible(menu); ShowWindow(f->h,SW_SHOWNOACTIVATE); SetWindowPos(f->h,m?menu:HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE); } } }
// called once per game frame from the main thread
inline void frame(int rendered){ if(!icon) return; debugShot(); { static const char* c=getenv("MENU_CLICKS"); static DWORD nextC=0; if(c&&*c&&menu&&IsWindowVisible(menu)){ DWORD now=GetTickCount(); if(!nextC) nextC=now+1500; if(now>=nextC){ nextC=now+700; int x=0,y=0,wd=0; if(*c=='w'&&sscanf(c+1,"%d,%d,%d",&x,&y,&wd)==3){ POINT p{x,y}; ClientToScreen(menu,&p); SendMessageW(menu,WM_MOUSEWHEEL,MAKEWPARAM(0,wd*120),MAKELPARAM(p.x,p.y)); } else if(*c=='A'){ menuvm::pressAll(); } else if(*c=='F'){ int x2,y2; if(sscanf(c+1,"%d,%d,%d,%d",&x,&y,&x2,&y2)==4&&!droidplug::wins.empty()){ auto*w=droidplug::wins[0]; printf("[menu] window at %.0f,%.0f\n",w->x,w->y); droidplug::winDown(w,(float)x,(float)y); droidplug::winMove((x+x2)/2.f,(y+y2)/2.f,2); droidplug::winMove((float)x2,(float)y2,2); droidplug::winMove((float)x2,(float)y2,1); drawFloats(); printf("[menu] window moved to %.0f,%.0f\n",w->x,w->y); } } else if(*c=='L'&&sscanf(c+1,"%d,%d",&x,&y)==2){ float k=P(); droidui::down(x/k,y/k); droidui::touch.t0-=600; droidui::longPress(); droidui::up(x/k,y/k); } else if(*c=='d'){ float x1,y1,x2,y2; if(sscanf(c+1,"%f,%f,%f,%f",&x1,&y1,&x2,&y2)==4){ droidui::down(x1,y1); droidui::move((x1+x2)/2,(y1+y2)/2); droidui::move(x2,y2); droidui::up(x2,y2); } } else if(*c=='n'){ unsigned long long p=0; droid::u64 a=(droid::u64)base+strtoull(c+1,0,10); if(memOk(a,8,false)) p=*(unsigned long long*)a; string s; for(int i=0;p&&i<40&&memOk(p+i*2,2,false);i++){ unsigned short h=*(unsigned short*)(p+i*2); if(!h) break; s+=h<128?(char)h:'?'; } printf("[menu] name at %s: \"%s\" (lib+%lld)\n",c+1,s.c_str(),(long long)(p-(unsigned long long)base)); } else if(*c=='k'){ for(const char*q=c+1;*q&&*q!=';';q++) SendMessageW(menu,WM_CHAR,*q=='<'?8:*q,0); } else if(*c=='r'&&sscanf(c+1,"%d,%d",&x,&y)==2){ printf("[menu] memory at lib+%d:",x); for(int i=0;i<y;i++) printf(" %d",(int)base[x+i]); printf("\n"); } else if(sscanf(c,"%d,%d",&x,&y)==2){ LPARAM l=MAKELPARAM(x,y); SendMessageW(menu,WM_LBUTTONDOWN,MK_LBUTTON,l); SendMessageW(menu,WM_LBUTTONUP,0,l); } c=strchr(c,';'); c=c?c+1:""; } } } DWORD now=GetTickCount(); if(now-fpsT>=500){ fpsNow=(rendered-frames)*1000.0/std::max<DWORD>(1,now-fpsT); frames=rendered; fpsT=now; if(fpsWin&&IsWindowVisible(fpsWin)) drawFps(); }
  { std::vector<std::pair<string,string>> q; { std::lock_guard<std::mutex> g(qmx); q.swap(toastQ); } for(auto&t:q) toast(t.first,t.second); }
  if(closeQ.exchange(false)&&menu&&IsWindowVisible(menu)) closeMenu();
  if(engine==2&&menuvm::vm){ static DWORD lastTask=0; if(now-lastTask>=16){ lastTask=now; size_t before=droid::tasks.size(); droid::runTasks(*menuvm::vm); if(droid::tasks.size()!=before) redrawQ=true; } if(menu&&IsWindowVisible(menu)&&(redrawQ.exchange(false)||now-engineDrawn>=(droidui::typing()||!droid::tasks.empty()?50u:250u)||now-openedAt<400)) drawMenu(); if(menu&&GetCapture()==menu&&droidui::longPress()){ redrawQ=true; } droidplug::stepAnims(); static DWORD lastF=0; if(!droidplug::wins.empty()&&now-lastF>=(droidplug::moving()?16u:100u)){ lastF=now; drawFloats(); } }
  if(getenv("MENU_SHOT")&&base){ static int last[4]={1000,2500,4500,6000}; int*v=(int*)(base+45220640); if(memcmp(v,last,16)){ memcpy(last,v,16); printf("[menu] store prices now %d %d %d %d\n",v[0],v[1],v[2],v[3]); } }
  static DWORD lastFreeze=0; if(now-lastFreeze>=100){ lastFreeze=now; for(auto&f:frozen) put(f.v,f.a,f.t); }
  if(toastWin&&IsWindowVisible(toastWin)&&now>toastUntil) ShowWindow(toastWin,SW_HIDE);
  if(started&&!splashDone){ drawSplash(); if(now-splashT0>=21*120){ splashDone=true; doneAt=now; drawSplash(); } }
  else if(splashDone&&doneAt&&now-doneAt>=1000&&(engine==2||engine==-1||now-doneAt>=20000)){ if(engine!=2&&engine!=-1){ engine=-1; printf("[menu] original menu code still starting, using the PC menu\n"); } doneAt=0; ShowWindow(splash,SW_HIDE); rescale(); openedAt=now; typeStart=now+800; if(engine==2) menuvm::startTitle(); ShowWindow(menu,SW_SHOW); SetWindowPos(menu,HWND_TOP,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE); SetForegroundWindow(menu); drawMenu(); if(engine!=2&&getenv("MENU_VC")) for(Row*r:home.rows) if(titleOf(r)=="Street Store Brush VC") r->click(); if(engine!=2&&getenv("MENU_DLG")) for(Row*r:home.rows) if(titleOf(r)=="Multiplayer mode character control") r->get("Select button")->click(); }
  if(engine!=2&&menu&&IsWindowVisible(menu)&&(now-openedAt<1200||(typeStart&&now-typeStart<5000)||focus||(now/40)%3==0)) drawMenu();
  static RECT lastC{}; RECT c=client(); if(memcmp(&c,&lastC,sizeof c)){ int dx=c.left-lastC.left,dy=c.top-lastC.top; bool first=!lastC.right; lastC=c; float oldS=S; rescale(); if(first||iconAt.x<0){ int n=(int)dp(60); iconAt={(c.left+c.right-n)/2,(c.top+c.bottom-n)/2}; } else { iconAt.x+=dx; iconAt.y+=dy; } if(oldS!=S||first) drawIcon(); else SetWindowPos(icon,0,iconAt.x,iconAt.y,0,0,SWP_NOSIZE|SWP_NOZORDER|SWP_NOACTIVATE); if(menu&&IsWindowVisible(menu)) drawMenu(); } }

inline void startEngine(){ if(engine!=0||getenv("MENU_PC_ONLY")) { if(engine==0) engine=-1; return; } engine=1;
  using namespace droid; dhost.density=2.75f; dhost.screenH=1080; { RECT r=client(); dhost.screenW=std::max(1080,(int)(1080.0*(r.right-r.left)/std::max(1L,r.bottom-r.top))); }
  dhost.memOk=memOk;
  { std::string s=GDIR+"/fs/storage/emulated/0"; int n=MultiByteToWideChar(CP_ACP,0,s.c_str(),-1,0,0); std::wstring w(n?n-1:0,0); if(n) MultiByteToWideChar(CP_ACP,0,s.c_str(),-1,w.data(),n); dhost.storage=w; }
  dhost.toast=[](const std::u16string&a,const std::u16string&b){ if(engine==1) return; /* start-up notes such as the phone-only plugin page */ std::lock_guard<std::mutex> g(qmx); toastQ.push_back({U8(a),U8(b)}); };
  dhost.closeMenu=[]{ closeQ=true; };
  dhost.windowLayout=[](int w,int){ bool f=w<0; if(f!=full){ full=f; redrawQ=true; } };
  static std::mutex fmx; static std::map<string,G::FontFamily*> fams; static std::vector<std::vector<unsigned char>> fbytes;
  dhost.typeface=[](const std::string& a)->void*{ if(a.empty()||a=="mono") return nullptr; std::lock_guard<std::mutex> g(fmx); auto it=fams.find(a); if(it!=fams.end()) return it->second; std::vector<unsigned char> b; G::FontFamily* f=nullptr;
    if(asset(a,b)&&!b.empty()){ fbytes.push_back(std::move(b)); auto* c=new G::PrivateFontCollection; c->AddMemoryFont(fbytes.back().data(),(INT)fbytes.back().size()); int n=c->GetFamilyCount(); if(n>0){ std::vector<G::FontFamily> all(n); int got=0; c->GetFamilies(n,all.data(),&got); f=all[0].Clone(); } } return fams[a]=f; };
  dhost.image=[](const std::vector<unsigned char>& b,int& w,int& h)->void*{ if(b.empty()) return nullptr; HGLOBAL hg=GlobalAlloc(GMEM_MOVEABLE,b.size()); memcpy(GlobalLock(hg),b.data(),b.size()); GlobalUnlock(hg); IStream* st=nullptr; if(CreateStreamOnHGlobal(hg,TRUE,&st)!=S_OK) return nullptr; G::Bitmap* t=G::Bitmap::FromStream(st); st->Release(); if(!t||t->GetLastStatus()!=G::Ok){ delete t; return nullptr; } G::Bitmap* own=t->Clone(0,0,t->GetWidth(),t->GetHeight(),PixelFormat32bppPARGB); delete t; w=own->GetWidth(); h=own->GetHeight(); return own; };
  menuvm::bases=[]{ menuvm::Bases b; b.lib=(unsigned long long)base; b.fmod=(unsigned long long)fmodBase; unsigned long long p=0; if(memOk((unsigned long long)base+48364248,8,false)) p=*(unsigned long long*)(base+48364248); b.malloc3211608=p?p+44:0; return b; };
  menuvm::freeze=[](unsigned long long a,int t,const string& v){ if(getenv("MENU_SHOT")) printf("[menu] hold %s at lib+%llx (type %d, memory %s)\n",v.c_str(),a-(unsigned long long)base,t,memOk(a,4,true)?"ok":"not writable"); if(t==0||t==1||t==4||t==5) freeze(v,(unsigned char*)a,t==0?TINT:t==1?TFLOAT:t==4?TBYTE:TQWORD); else menuvm::writeValue(a,t,v); };
  menuvm::unfreeze=[](unsigned long long a){ unfreeze((unsigned char*)a); };
  menuvm::extraInstall=[](droid::VM& v){ droidui::installCanvas(v); droidplug::install(v); }; droidplug::fpsNow=[]{ return (float)fpsNow; };
  { std::string s=GDIR+"/fs/data/user/0/"+PKG+"/files"; int n=MultiByteToWideChar(CP_ACP,0,s.c_str(),-1,0,0); std::wstring w(n?n-1:0,0); if(n) MultiByteToWideChar(CP_ACP,0,s.c_str(),-1,w.data(),n); droidplug::saves=w; }
  std::thread([]{ /* some pages work out their addresses while they are built, so the game's own memory must be there first */ DWORD w0=GetTickCount(); while(menuvm::bases&&!menuvm::bases().malloc3211608&&GetTickCount()-w0<60000) Sleep(50); printf("[menu] game memory ready after %lu ms\n",GetTickCount()-w0); DWORD t0=GetTickCount(); bool ok=menuvm::start(asset); if(ok){ printf("[menu] original menu code ready in %lu ms\n",GetTickCount()-t0); engine=2; } else { printf("[menu] original menu code could not run (%s), using the PC menu\n",menuvm::error.c_str()); engine=-1; } }).detach(); }
inline bool install(unsigned char* gameBase,HWND game,std::function<bool(const string&,std::vector<unsigned char>&)> readAsset){
  base=gameBase; owner=game; asset=readAsset; int*p=(int*)(base+45220640); if(!(p[0]==1000&&p[1]==2500&&p[2]==4500&&p[3]==6000)){ printf("[menu] this is not the NBA2K27 12SB MENU game library, menu off\n"); base=nullptr; return false; }
  static ULONG_PTR tok; G::GdiplusStartupInput in; G::GdiplusStartup(&tok,&in,0);
  fonts=new G::PrivateFontCollection; for(auto f:{"assets/font/PixelFont.ttf","assets/font/DroidSansMono.ttf"}){ std::vector<unsigned char> b; if(asset(f,b)&&!b.empty()){ keep.push_back(std::move(b)); fonts->AddMemoryFont(keep.back().data(),(INT)keep.back().size()); } }
  int n=fonts->GetFamilyCount(); if(n>0){ G::FontFamily* fs=new G::FontFamily[n]; int got=0; fonts->GetFamilies(n,fs,&got); for(int i=0;i<got;i++){ WCHAR nm[LF_FACESIZE]; fs[i].GetFamilyName(nm); if(wcsstr(nm,L"Mono")) mono=&fs[i]; else pixel=&fs[i]; } }
  { std::vector<unsigned char> b; if(asset("assets/Joker.json",b)&&!b.empty()){ HGLOBAL hg=GlobalAlloc(GMEM_MOVEABLE,b.size()); memcpy(GlobalLock(hg),b.data(),b.size()); GlobalUnlock(hg); IStream* st=nullptr; if(CreateStreamOnHGlobal(hg,TRUE,&st)==S_OK){ joker=G::Bitmap::FromStream(st); st->Release(); } } }
  buildHome(); shown=&home;
  icon=layered(iconProc,L"nba2k20menuIcon"); splash=layered(passive,L"nba2k20menuSplash"); menu=layered(menuProc,L"nba2k20menu"); toastWin=layered(passive,L"nba2k20menuToast"); fpsWin=layered(passive,L"nba2k20menuFps");
  rescale(); if(getenv("MENU_TEST")||getenv("MENU_SHOT")){ iconOn=true; ShowWindow(icon,SW_SHOWNOACTIVATE); } frame(0);
  if(getenv("MENU_TEST")) openMenu();
  printf("[menu] 12 SB MENU ready: F1 shows or hides the floating icon (fonts %d, icon %s)\n",n,joker?"yes":"no"); return true; }
}
