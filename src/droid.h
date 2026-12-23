#pragma once
#pragma push_macro("N")
#pragma push_macro("D")
#undef N
#undef D
// Java and Android library parts used by the modded APK's menu code, re-created for the PC port.
#include "dvm.h"
#include <windows.h>
#include <chrono>
#include <random>
#include <array>

namespace droid {
using namespace dvm;

// ---------------- what the game side provides ----------------
struct Host{
  std::function<bool(const std::string&,std::vector<u8>&)> asset;      // read a file from the APK ("assets/...")
  std::function<void(const std::u16string&,const std::u16string&)> toast;
  std::function<void()> closeMenu;
  std::function<void(int,int)> windowLayout;                               // MyDialogFragment.window.setLayout
  std::function<void*(const std::string&)> typeface;                       // asset font -> renderer font handle
  std::function<void*(const std::vector<u8>&,int&,int&)> image;            // decode picture bytes -> renderer bitmap
  std::function<float(void*,const std::u16string&,float)> textWidth;       // font, text, px size
  std::function<float(void*,float)> lineHeight;
  std::string prefsDir;                                                    // where SharedPreferences are kept
  float density=2.75f; int screenW=2200, screenH=1080;                      // the phone the menu thinks it runs on
  std::wstring storage;                                                    // folder that stands for the phone's /storage/emulated/0
  std::function<bool(u64,size_t,bool)> memOk;                              // address readable / writable
};
inline Host dhost;
inline double nowMs(){ using namespace std::chrono; return duration<double,std::milli>(steady_clock::now().time_since_epoch()).count(); }

// ---------------- objects ----------------
struct VecPath{ std::string d; u32 fill=0,stroke=0; float sw=0; };
struct Drawable: Obj{ std::vector<int> states; /* type 4: one layer per state, 1 selected, 2 pressed */ std::vector<VecPath> paths; float iw=-1,ih=-1,vw=1,vh=1,dashW=0,dashGap=0; bool hasPad=false; float padr[4]={0,0,0,0}; std::vector<std::array<float,7>> lparams; float bl=0,bt=0,br=0,bb=0; int type=0; u32 color=0; bool hasColor=false; std::vector<u32> colors; int orient=0; float radius=0; std::vector<float> radii; float strokeW=0; u32 strokeC=0; int shape=0; std::vector<Drawable*> layers; void* bmp=nullptr; int bw=0,bh=0; };
struct Bitmap: Obj{ void* img=nullptr; int w=0,h=0; };
struct Typeface: Obj{ void* font=nullptr; int style=0; };
struct Shader: Obj{ float x0=0,y0=0,x1=0,y1=0; std::vector<u32> colors; std::vector<float> pos; int tile=0; };
enum Kind{ K_VIEW, K_LINEAR, K_FRAME, K_SCROLL, K_HSCROLL, K_TEXT, K_EDIT, K_BUTTON, K_CHECK, K_IMAGE, K_FLIPPER, K_PROGRESS, K_LIST, K_SEEK };
struct View: Obj{ bool selected=false; Drawable* fg=nullptr; std::vector<std::pair<int,u32>> colors; float fixW=0,fixH=0,lastW=-1,lastH=-1; Obj* itemLong=nullptr; int kind=K_VIEW; View* parent=nullptr; std::vector<View*> kids; Obj* lp=nullptr; float pad[4]={0,0,0,0}; Drawable* bg=nullptr; int vis=0; float alpha=1,sx=1,sy=1,tx=0,ty=0;
  Obj* click=nullptr,*longClick=nullptr,*touch=nullptr,*checkL=nullptr,*tag=nullptr; std::map<s32,Obj*> tags; s32 id=-1; int orient=0; int gravity=0x33; float weightSum=-1; float minW=0,minH=0;
  std::u16string text,hint; u32 color=0xDE000000, hintColor=0x61000000; float textSize=14*2.75f; bool single=false, caps=false; int maxLines=0; Typeface* face=nullptr; int faceStyle=0; Shader* shader=nullptr; float shR=0,shDx=0,shDy=0; u32 shC=0; float letter=0;
  Bitmap* bitmap=nullptr; Drawable* imgD=nullptr; int scaleType=3; bool checked=false; int shown=0; float scrollX=0,scrollY=0; int progress=0,maxProgress=100;
  float mw=0,mh=0,x=0,y=0,w=0,h=0; bool pressed=false, focused=false, clickable=false, enabled=true; Obj* adapter=nullptr; Obj* itemClick=nullptr; };
struct Dialog: Obj{ std::u16string title, message; std::vector<std::u16string> items; std::vector<bool> checks; Obj* itemsL=nullptr; Obj* multiL=nullptr; std::u16string posText,negText,neuText; Obj* posL=nullptr,*negL=nullptr,*neuL=nullptr; View* content=nullptr; bool cancelable=true, showing=false; Obj* boolArr=nullptr; View* btn[3]={}; /* the OK, Cancel and Neutral buttons, once the menu has asked for them */ };
struct Prefs: Obj{ std::string name; std::map<std::string,std::pair<char,std::u16string>> v; void save(); void load(); };
struct Stream: Obj{ std::vector<u8> d; size_t pos=0; };
struct Lines: Obj{ Stream* s=nullptr; };
struct Mem: Obj{ u64 pos=0; };
struct Buf: Obj{ std::vector<u8> d; size_t pos=0; bool le=false; Arr* backing=nullptr; };
struct ListO: Obj{ std::vector<Obj*> v; };
struct MapO: Obj{ std::vector<std::pair<Obj*,Obj*>> v; };
struct Iter: Obj{ std::vector<Obj*> v; size_t i=0; };
struct Entry: Obj{ Obj* key=nullptr; Obj* val=nullptr; };
struct Anim: Obj{ View* target=nullptr; std::vector<std::pair<std::string,float>> props; std::vector<Obj*> parts; Obj* listener=nullptr; Obj* update=nullptr; std::vector<float> vals; double dur=300,delay=0; bool durSet=false,seq=false; int curve=0; float tension=2; };
struct Task{ double at; Obj* runnable; };
inline std::vector<Task> tasks; inline std::vector<Dialog*> dialogs; inline Obj* theContext=nullptr; inline View* focusView=nullptr;

inline std::u16string S(VM&vm,Obj*o){ return vm.toStr(o); }
inline View* V(Obj*o){ return dynamic_cast<View*>(o); }
inline Val& lpf(VM&vm,Obj*lp,const char*n){ if(!lp->extra) lp->extra=new std::map<std::string,Val>; (void)vm; return (*lp->extra)[n]; }
inline Obj* newLP(VM&vm,const char*cls,int w,int h){ Obj* o=vm.newObj(cls); lpf(vm,o,"width")=I(w); lpf(vm,o,"height")=I(h); lpf(vm,o,"gravity")=I(-1); return o; }
inline void post(Obj* r,double delay){ tasks.push_back({nowMs()+delay,r}); }
// The menu's own threads (new Thread(..).start()). Some of them loop for as long as a switch is on: write, sleep 20 ms, again. Each one gets its own stack and stops at
// Thread.sleep until its time is up, so the loop goes on for as long as it should while the game keeps running. All of them run on the thread that calls runTasks.
struct Co{ VM* vm=nullptr; Obj* run=nullptr; void* stack=nullptr; double wake=0; bool done=false; };
inline std::vector<Co*> threads; inline Co* curCo=nullptr; inline void* mainStack=nullptr;
inline void startThread(VM&vm,Obj* r){ Co* c=new Co; c->vm=&vm; c->run=r; threads.push_back(c); }
inline void WINAPI coMain(void* p){ Co* c=(Co*)p; try{ c->vm->callVirtual(c->run,"run","()V",{}); } catch(JThrow&e){ c->vm->log("thread: "+c->vm->describe(e.ex)); } catch(std::exception&e){ c->vm->log(std::string("thread: ")+e.what()); } c->done=true; SwitchToFiber(mainStack); }
inline void coSleep(double ms){ if(!curCo) return; curCo->wake=nowMs()+ms; SwitchToFiber(mainStack); }
inline void runThreads(VM&vm){ if(curCo||threads.empty()) return; if(!mainStack){ mainStack=IsThreadAFiber()?GetCurrentFiber():ConvertThreadToFiberEx(nullptr,FIBER_FLAG_FLOAT_SWITCH); if(!mainStack){ vm.warn("menu threads are not available"); return; } } double t=nowMs(); size_t n=threads.size();
  for(size_t i=0;i<n;i++){ Co* c=threads[i]; if(c->wake>t) continue; if(!c->stack) c->stack=CreateFiberEx(65536,4<<20,FIBER_FLAG_FLOAT_SWITCH,coMain,c); if(!c->stack){ c->done=true; continue; } long long b=vm.budget; Val was=vm.ret; vm.budget=20000000; curCo=c; SwitchToFiber(c->stack); curCo=nullptr; vm.budget=b; vm.ret=was; }
  for(size_t i=threads.size();i-->0;) if(threads[i]->done){ if(threads[i]->stack) DeleteFiber(threads[i]->stack); delete threads[i]; threads.erase(threads.begin()+i); } }
inline void runTasks(VM&vm){ runThreads(vm); double t=nowMs(); for(size_t i=0;i<tasks.size();){ if(tasks[i].at<=t){ Obj* r=tasks[i].runnable; tasks.erase(tasks.begin()+i); try{ vm.budget=20000000; if(dynamic_cast<Anim*>(r)) continue; vm.callVirtual(r,"run","()V",{}); } catch(JThrow&e){ vm.log("task: "+vm.describe(e.ex)); } } else i++; } }
inline Obj* boxI(VM&vm,s32 v){ Box*b=new Box; b->k=vm.find("Ljava/lang/Integer;"); b->v=I(v); return b; }
inline Obj* box(VM&vm,const char*cls,Val v){ Box*b=new Box; b->k=vm.find(cls); b->v=v; return b; }

// ---------------- Java number parsing like the JDK ----------------
inline bool parseLong(const std::u16string&s,int radix,s64&out){ size_t i=0; bool neg=false; if(s.empty()) return false; if(s[0]=='-'||s[0]=='+'){ neg=s[0]=='-'; i=1; } if(i>=s.size()) return false; s64 v=0; for(;i<s.size();i++){ int d=s[i]>='0'&&s[i]<='9'?s[i]-'0':s[i]>='a'&&s[i]<='z'?s[i]-'a'+10:s[i]>='A'&&s[i]<='Z'?s[i]-'A'+10:99; if(d>=radix) return false; v=v*radix+d; } out=neg?-v:v; return true; }
inline bool parseDouble(std::u16string s,double&out){ while(!s.empty()&&s.back()<=' ') s.pop_back(); size_t b=0; while(b<s.size()&&s[b]<=' ') b++; s=s.substr(b); if(!s.empty()&&(s.back()=='f'||s.back()=='F'||s.back()=='d'||s.back()=='D')) s.pop_back(); if(s.empty()) return false; std::string a=U8(s); for(char c:a) if(!(isdigit((unsigned char)c)||c=='.'||c=='-'||c=='+'||c=='e'||c=='E'||c=='x'||c=='X'||isalpha((unsigned char)c))) return false; char*e; out=strtod(a.c_str(),&e); return *e==0; }

// ---------------- string formatting for String.format ----------------
inline std::u16string jformat(VM&vm,const std::u16string&fmt,Arr* args){ std::string f=U8(fmt), o; size_t ai=0; for(size_t i=0;i<f.size();i++){ if(f[i]!='%'){ o+=f[i]; continue; } size_t j=i+1; std::string spec="%"; while(j<f.size()&&strchr("-+ 0#.123456789",f[j])) spec+=f[j++]; if(j>=f.size()) break; char c=f[j]; i=j; if(c=='%'){ o+='%'; continue; } if(c=='n'){ o+='\n'; continue; }
    Obj* a=args&&ai<args->v.size()?args->v[ai++].r:nullptr; char b[256]; Box* bx=dynamic_cast<Box*>(a);
    if(c=='d'||c=='x'||c=='X'){ s64 v=0; if(bx){ std::string n=bx->k->name; v=n=="Ljava/lang/Long;"?asJ(bx->v):asI(bx->v); } snprintf(b,256,(spec+"ll"+c).c_str(),(long long)v); o+=b; }
    else if(c=='f'||c=='e'||c=='g'){ double v=0; if(bx){ std::string n=bx->k->name; v=n=="Ljava/lang/Float;"?asF(bx->v):n=="Ljava/lang/Double;"?asD(bx->v):n=="Ljava/lang/Long;"?(double)asJ(bx->v):asI(bx->v); } snprintf(b,256,(spec+c).c_str(),v); o+=b; }
    else { std::string v=U8(vm.toStr(a)); snprintf(b,256,(spec+"s").c_str(),v.c_str()); o+=b; } } return U16(o); }

// ---------------- simple regex for String.split (literal or a few escapes) ----------------
inline std::vector<std::u16string> jsplit(const std::u16string&s,const std::u16string&re){ std::vector<std::u16string> out; std::u16string sep; bool ws=false;
  if(re==u"\\s+"||re==u" +"||re==u"\\s") ws=true; else { for(size_t i=0;i<re.size();i++){ if(re[i]=='\\'&&i+1<re.size()){ sep+=re[++i]; } else if(re[i]=='['&&re.size()==i+3&&re[i+2]==']'){ sep+=re[i+1]; break; } else sep+=re[i]; } }
  if(ws){ std::u16string cur; for(char16_t c:s){ if(c==' '||c=='\t'||c=='\n'||c=='\r'){ out.push_back(cur); cur.clear(); while(false){} } else cur+=c; } out.push_back(cur); std::vector<std::u16string> o2; for(size_t i=0;i<out.size();i++) if(!(out[i].empty()&&i>0&&false)) o2.push_back(out[i]); out=o2; }
  else if(sep.empty()){ for(char16_t c:s) out.push_back(std::u16string(1,c)); }
  else { size_t p=0; for(;;){ size_t q=s.find(sep,p); if(q==std::u16string::npos){ out.push_back(s.substr(p)); break; } out.push_back(s.substr(p,q-p)); p=q+sep.size(); } }
  while(!out.empty()&&out.back().empty()) out.pop_back(); if(out.empty()) out.push_back(u""); return out; }

inline void Prefs::save(){ if(dhost.prefsDir.empty()) return; CreateDirectoryA(dhost.prefsDir.c_str(),0); FILE* f=fopen((dhost.prefsDir+"/"+name+".txt").c_str(),"wb"); if(!f) return; for(auto&kv:v){ std::string val=U8(kv.second.second); for(auto&c:val) if(c=='\n') c='\x1f'; fprintf(f,"%c %s\t%s\n",kv.second.first,kv.first.c_str(),val.c_str()); } fclose(f); }
inline void Prefs::load(){ if(dhost.prefsDir.empty()) return; FILE* f=fopen((dhost.prefsDir+"/"+name+".txt").c_str(),"rb"); if(!f) return; char line[8192]; while(fgets(line,sizeof line,f)){ std::string l(line); while(!l.empty()&&(l.back()=='\n'||l.back()=='\r')) l.pop_back(); if(l.size()<3) continue; size_t t=l.find('\t'); if(t==std::string::npos) continue; std::string val=l.substr(t+1); for(auto&c:val) if(c=='\x1f') c='\n'; v[l.substr(2,t-2)]={l[0],U16(val)}; } fclose(f); }

// ---------------- install ----------------
inline void install(VM& vm){
  auto N=[&](const std::string&cls,const std::string&m,Native fn){ vm.natives[cls+"->"+m]=fn; };
  auto SUP=[&](const std::string&c,const std::string&s){ vm.nsuper[c]=s; };
  auto MK=[&](const std::string&c,std::function<Obj*()> f){ vm.nmake[c]=f; };
  auto ST=[&](const std::string&c,const std::string&n,std::function<Val()> f){ vm.nstatics[c+"->"+n]=f; };
  auto NUL=Val();
  // ---- class tree ----
  for(auto&p:std::vector<std::pair<const char*,const char*>>{
    {"Ljava/lang/Exception;","Ljava/lang/Throwable;"},{"Ljava/lang/Error;","Ljava/lang/Throwable;"},{"Ljava/lang/RuntimeException;","Ljava/lang/Exception;"},{"Ljava/io/IOException;","Ljava/lang/Exception;"},{"Ljava/io/FileNotFoundException;","Ljava/io/IOException;"},
    {"Ljava/lang/IllegalArgumentException;","Ljava/lang/RuntimeException;"},{"Ljava/lang/NumberFormatException;","Ljava/lang/IllegalArgumentException;"},{"Ljava/lang/NullPointerException;","Ljava/lang/RuntimeException;"},{"Ljava/lang/ArithmeticException;","Ljava/lang/RuntimeException;"},
    {"Ljava/lang/IndexOutOfBoundsException;","Ljava/lang/RuntimeException;"},{"Ljava/lang/ArrayIndexOutOfBoundsException;","Ljava/lang/IndexOutOfBoundsException;"},{"Ljava/lang/StringIndexOutOfBoundsException;","Ljava/lang/IndexOutOfBoundsException;"},{"Ljava/lang/ClassCastException;","Ljava/lang/RuntimeException;"},
    {"Ljava/lang/UnsupportedOperationException;","Ljava/lang/RuntimeException;"},{"Ljava/lang/IllegalStateException;","Ljava/lang/RuntimeException;"},{"Ljava/lang/InterruptedException;","Ljava/lang/Exception;"},{"Ljava/lang/NegativeArraySizeException;","Ljava/lang/RuntimeException;"},
    {"Ljava/lang/VerifyError;","Ljava/lang/Error;"},{"Ljava/lang/AbstractMethodError;","Ljava/lang/Error;"},{"Ljava/lang/NoSuchMethodError;","Ljava/lang/Error;"},{"Landroid/content/pm/PackageManager$NameNotFoundException;","Ljava/lang/Exception;"},{"Lorg/json/JSONException;","Ljava/lang/Exception;"},
    {"Ljava/lang/StringBuilder;","Ljava/lang/StringBuffer;"},{"Ljava/util/LinkedHashMap;","Ljava/util/HashMap;"},{"Ljava/util/TreeMap;","Ljava/util/HashMap;"},{"Ljava/util/concurrent/ConcurrentHashMap;","Ljava/util/HashMap;"},{"Ljava/util/Hashtable;","Ljava/util/HashMap;"},
    {"Ljava/util/Vector;","Ljava/util/ArrayList;"},{"Ljava/util/LinkedList;","Ljava/util/ArrayList;"},{"Ljava/util/HashSet;","Ljava/util/ArrayList;"},{"Ljava/util/LinkedHashSet;","Ljava/util/HashSet;"},{"Ljava/util/TreeSet;","Ljava/util/HashSet;"},{"Ljava/util/concurrent/CopyOnWriteArrayList;","Ljava/util/ArrayList;"},
    {"Ljava/io/BufferedReader;","Ljava/io/Reader;"},{"Ljava/io/InputStreamReader;","Ljava/io/Reader;"},{"Ljava/io/ByteArrayInputStream;","Ljava/io/InputStream;"},
    {"Landroid/view/ViewGroup;","Landroid/view/View;"},{"Landroid/widget/LinearLayout;","Landroid/view/ViewGroup;"},{"Landroid/widget/FrameLayout;","Landroid/view/ViewGroup;"},{"Landroid/widget/RelativeLayout;","Landroid/view/ViewGroup;"},{"Landroid/widget/ScrollView;","Landroid/widget/FrameLayout;"},
    {"Landroid/widget/HorizontalScrollView;","Landroid/widget/FrameLayout;"},{"Landroid/widget/ViewAnimator;","Landroid/widget/FrameLayout;"},{"Landroid/widget/ViewFlipper;","Landroid/widget/ViewAnimator;"},{"Landroid/widget/TextView;","Landroid/view/View;"},{"Landroid/widget/EditText;","Landroid/widget/TextView;"},
    {"Landroid/widget/Button;","Landroid/widget/TextView;"},{"Landroid/widget/CompoundButton;","Landroid/widget/Button;"},{"Landroid/widget/CheckBox;","Landroid/widget/CompoundButton;"},{"Landroid/widget/Switch;","Landroid/widget/CompoundButton;"},{"Landroid/widget/ImageView;","Landroid/view/View;"},
    {"Landroid/widget/ProgressBar;","Landroid/view/View;"},{"Landroid/widget/AbsSeekBar;","Landroid/widget/ProgressBar;"},{"Landroid/widget/SeekBar;","Landroid/widget/AbsSeekBar;"},{"Landroid/widget/AdapterView;","Landroid/view/ViewGroup;"},{"Landroid/widget/AbsListView;","Landroid/widget/AdapterView;"},{"Landroid/widget/ListView;","Landroid/widget/AbsListView;"},{"Landroid/widget/Spinner;","Landroid/widget/AdapterView;"},
    {"Landroid/widget/LinearLayout$LayoutParams;","Landroid/view/ViewGroup$MarginLayoutParams;"},{"Landroid/widget/FrameLayout$LayoutParams;","Landroid/view/ViewGroup$MarginLayoutParams;"},{"Landroid/widget/RelativeLayout$LayoutParams;","Landroid/view/ViewGroup$MarginLayoutParams;"},{"Landroid/view/ViewGroup$MarginLayoutParams;","Landroid/view/ViewGroup$LayoutParams;"},
    {"Landroid/view/WindowManager$LayoutParams;","Landroid/view/ViewGroup$LayoutParams;"},{"Landroid/widget/AbsListView$LayoutParams;","Landroid/view/ViewGroup$LayoutParams;"},
    {"Landroid/graphics/drawable/GradientDrawable;","Landroid/graphics/drawable/Drawable;"},{"Landroid/graphics/drawable/ColorDrawable;","Landroid/graphics/drawable/Drawable;"},{"Landroid/graphics/drawable/LayerDrawable;","Landroid/graphics/drawable/Drawable;"},{"Landroid/graphics/drawable/BitmapDrawable;","Landroid/graphics/drawable/Drawable;"},{"Landroid/graphics/drawable/StateListDrawable;","Landroid/graphics/drawable/Drawable;"},
    {"Landroid/graphics/LinearGradient;","Landroid/graphics/Shader;"},{"Landroid/text/TextPaint;","Landroid/graphics/Paint;"},{"Landroid/app/AlertDialog;","Landroid/app/Dialog;"},{"Landroid/app/Activity;","Landroid/content/Context;"},{"Landroid/app/Service;","Landroid/content/Context;"},{"Landroid/app/Application;","Landroid/content/Context;"},{"Landroid/content/ContextWrapper;","Landroid/content/Context;"},
    {"Landroid/animation/ValueAnimator;","Landroid/animation/Animator;"},{"Landroid/animation/ObjectAnimator;","Landroid/animation/ValueAnimator;"},{"Landroid/animation/AnimatorSet;","Landroid/animation/Animator;"},{"Landroid/animation/AnimatorListenerAdapter;","Ljava/lang/Object;"},
    {"Ljava/util/TimerTask;","Ljava/lang/Object;"},{"Ljava/lang/Thread;","Ljava/lang/Object;"},{"Landroid/text/SpannableString;","Ljava/lang/String;"},{"Landroid/text/SpannableStringBuilder;","Ljava/lang/StringBuffer;"} }) SUP(p.first,p.second);
  vm.nifaces["Ljava/lang/String;"]={"Ljava/lang/CharSequence;","Landroid/text/Editable;","Ljava/lang/Comparable;"}; vm.nifaces["Ljava/lang/StringBuffer;"]={"Ljava/lang/CharSequence;","Landroid/text/Editable;"};
  vm.nifaces["Ljava/util/ArrayList;"]={"Ljava/util/List;","Ljava/util/Collection;","Ljava/lang/Iterable;","Ljava/util/Set;"}; vm.nifaces["Ljava/util/HashMap;"]={"Ljava/util/Map;"}; vm.nifaces["Landroid/app/AlertDialog;"]={"Landroid/content/DialogInterface;"}; vm.nifaces["Landroid/view/ViewGroup;"]={"Landroid/view/ViewParent;"};
  vm.nifaces["Ljava/lang/Thread;"]={"Ljava/lang/Runnable;"};
  // ---- factories ----
  MK("Ljava/lang/Throwable;",[]{ return new Throwable; }); MK("Ljava/lang/String;",[]{ return new Str; }); MK("Ljava/lang/StringBuffer;",[]{ return new Str; });
  for(auto c:{"Ljava/lang/Integer;","Ljava/lang/Long;","Ljava/lang/Float;","Ljava/lang/Double;","Ljava/lang/Boolean;","Ljava/lang/Character;","Ljava/lang/Short;","Ljava/lang/Byte;"}) MK(c,[]{ return new Box; });
  MK("Ljava/util/ArrayList;",[]{ return new ListO; }); MK("Ljava/util/HashMap;",[]{ return new MapO; }); MK("Landroid/view/View;",[]{ return new View; });
  MK("Landroid/graphics/drawable/Drawable;",[]{ return new Drawable; }); MK("Landroid/graphics/Bitmap;",[]{ return new Bitmap; }); MK("Landroid/graphics/Typeface;",[]{ return new Typeface; }); MK("Landroid/graphics/Shader;",[]{ return new Shader; });
  MK("Landroid/app/Dialog;",[]{ return new Dialog; }); MK("Landroid/app/AlertDialog$Builder;",[]{ return new Dialog; }); MK("Landroid/content/SharedPreferences;",[]{ return new Prefs; }); MK("Ljava/io/InputStream;",[]{ return new Stream; }); MK("Ljava/io/Reader;",[]{ return new Lines; });
  MK("Ljava/io/RandomAccessFile;",[]{ return new Mem; }); MK("Ljava/nio/ByteBuffer;",[]{ return new Buf; }); MK("Landroid/animation/Animator;",[]{ return new Anim; }); MK("Landroid/view/ViewPropertyAnimator;",[]{ return new Anim; });
  auto kindOf=[&](const std::string&c){ return c; }; (void)kindOf;
  // views get their kind from their class chain when made
  auto viewKind=[&vm](View* v){ struct{ const char*n; int k; } t[]={{"Landroid/widget/EditText;",K_EDIT},{"Landroid/widget/CheckBox;",K_CHECK},{"Landroid/widget/Switch;",K_CHECK},{"Landroid/widget/Button;",K_BUTTON},{"Landroid/widget/TextView;",K_TEXT},{"Landroid/widget/ImageView;",K_IMAGE},{"Landroid/widget/ScrollView;",K_SCROLL},{"Landroid/widget/HorizontalScrollView;",K_HSCROLL},{"Landroid/widget/ViewAnimator;",K_FLIPPER},{"Landroid/widget/SeekBar;",K_SEEK},{"Landroid/widget/ProgressBar;",K_PROGRESS},{"Landroid/widget/ListView;",K_LIST},{"Landroid/widget/LinearLayout;",K_LINEAR},{"Landroid/widget/FrameLayout;",K_FRAME},{"Landroid/widget/RelativeLayout;",K_FRAME},{"Landroid/view/ViewGroup;",K_FRAME}};
    for(auto&e:t) if(vm.isA(v->k,e.n)){ v->kind=e.k; break; }
    if(v->kind==K_BUTTON){ v->gravity=17; v->minH=48*dhost.density; v->minW=64*dhost.density; v->pad[0]=v->pad[2]=16*dhost.density; v->pad[1]=v->pad[3]=4*dhost.density; v->caps=true; v->color=0xDE000000; Drawable* d=new Drawable; d->k=vm.find("Landroid/graphics/drawable/GradientDrawable;"); d->color=0xFFD6D7D7; d->hasColor=true; d->radius=2*dhost.density; v->bg=d; }
    if(v->kind==K_EDIT){ v->minH=48*dhost.density; v->pad[0]=v->pad[2]=4*dhost.density; v->pad[1]=v->pad[3]=10*dhost.density; v->gravity=0x13; v->clickable=true; Drawable* d=new Drawable; d->k=vm.find("Landroid/graphics/drawable/Drawable;"); d->type=9; v->bg=d; }
    if(v->kind==K_CHECK){ v->gravity=0x13; v->pad[0]=36*dhost.density; v->clickable=true; } };
  auto viewInit=[viewKind](VM&vm,Args&a)->Val{ View* v=V(a.o(0)); if(v){ viewKind(v); (void)vm; } return Val(); };
  for(auto c:{"Landroid/view/View;","Landroid/view/ViewGroup;","Landroid/widget/LinearLayout;","Landroid/widget/FrameLayout;","Landroid/widget/RelativeLayout;","Landroid/widget/ScrollView;","Landroid/widget/HorizontalScrollView;","Landroid/widget/ViewFlipper;","Landroid/widget/ViewAnimator;","Landroid/widget/TextView;","Landroid/widget/EditText;","Landroid/widget/Button;","Landroid/widget/CheckBox;","Landroid/widget/Switch;","Landroid/widget/CompoundButton;","Landroid/widget/ImageView;","Landroid/widget/ProgressBar;","Landroid/widget/SeekBar;","Landroid/widget/ListView;","Landroid/widget/Spinner;"}){
    for(auto d:{"(Landroid/content/Context;)V","(Landroid/content/Context;Landroid/util/AttributeSet;)V","(Landroid/content/Context;Landroid/util/AttributeSet;I)V","(Landroid/content/Context;Landroid/util/AttributeSet;II)V"}) N(c,std::string("<init>")+d,viewInit); }

  // ================= java.lang =================
  N("Ljava/lang/Object;","<init>()V",[](VM&,Args&)->Val{ return Val(); });
  N("Ljava/lang/Object;","toString()Ljava/lang/String;",[](VM&vm,Args&a)->Val{ Obj*o=a.o(0); if(auto s=dynamic_cast<Str*>(o)) return R(vm.str(s->s)); if(auto b=dynamic_cast<Box*>(o)){ char t=b->k->name=="Ljava/lang/Integer;"?'I':b->k->name=="Ljava/lang/Long;"?'J':b->k->name=="Ljava/lang/Float;"?'F':b->k->name=="Ljava/lang/Double;"?'D':b->k->name=="Ljava/lang/Boolean;"?'Z':b->k->name=="Ljava/lang/Character;"?'C':'I'; return R(vm.str(vm.valStr(b->v,t))); } if(auto t=dynamic_cast<Throwable*>(o)) return R(vm.str(U16(vm.describe(t)))); if(o->extra&&o->k->name=="Ljava/lang/Enum;") return (*o->extra)["name"]; if(o->extra&&o->extra->count("name")&&vm.isA(o,"Ljava/lang/Enum;")) return (*o->extra)["name"]; return R(vm.str(o->k->name.substr(1,o->k->name.size()-2)+"@"+std::to_string((uintptr_t)o%100000))); });
  N("Ljava/lang/Object;","hashCode()I",[](VM&vm,Args&a)->Val{ return I(vm.hash(a.o(0))); });
  N("Ljava/lang/Object;","equals(Ljava/lang/Object;)Z",[](VM&vm,Args&a)->Val{ Obj* x=a.o(0); if(dynamic_cast<Str*>(x)||dynamic_cast<Box*>(x)) return Z(vm.eq(x,a.o(1))); return Z(x==a.o(1)); });
  N("Ljava/lang/Object;","getClass()Ljava/lang/Class;",[](VM&vm,Args&a)->Val{ Obj* c=vm.newObj("Ljava/lang/Class;"); c->extra=new std::map<std::string,Val>; (*c->extra)["name"]=R(vm.str(a.o(0)->k->name)); return R(c); });
  N("Ljava/lang/Object;","clone()Ljava/lang/Object;",[](VM&vm,Args&a)->Val{ if(auto x=dynamic_cast<Arr*>(a.o(0))){ Arr* y=vm.arr(x->type,x->v.size()); y->v=x->v; return R(y); } return R(a.o(0)); });
  N("Ljava/lang/Object;","wait()V",[](VM&,Args&)->Val{ return Val(); }); N("Ljava/lang/Object;","notify()V",[](VM&,Args&)->Val{ return Val(); }); N("Ljava/lang/Object;","notifyAll()V",[](VM&,Args&)->Val{ return Val(); });
  { auto name=[](VM&vm,Obj* c)->std::string{ return c&&c->extra&&c->extra->count("name")?U8(vm.toStr((*c->extra)["name"].r)):"Ljava/lang/Object;"; };
    static std::function<Arr*(VM&,const std::string&,const std::vector<Val>&,size_t)> mk; mk=[](VM&vm,const std::string&el,const std::vector<Val>&dim,size_t i)->Arr*{ s32 n=asI(dim[i]); if(n<0) vm.raise("Ljava/lang/NegativeArraySizeException;",std::to_string(n)); Arr* x=vm.arr(std::string(dim.size()-i,'[')+el,n); if(i+1<dim.size()) for(auto&v:x->v) v=R(mk(vm,el,dim,i+1)); return x; };
    N("Ljava/lang/reflect/Array;","newInstance(Ljava/lang/Class;I)Ljava/lang/Object;",[name](VM&vm,Args&a)->Val{ return R(mk(vm,name(vm,a.o(0)),{a.v[1]},0)); });
    N("Ljava/lang/reflect/Array;","newInstance(Ljava/lang/Class;[I)Ljava/lang/Object;",[name](VM&vm,Args&a)->Val{ Arr* d=(Arr*)a.o(1); if(!d||d->v.empty()) vm.raise("Ljava/lang/IllegalArgumentException;","no sizes"); return R(mk(vm,name(vm,a.o(0)),d->v,0)); }); }
  N("Ljava/lang/Class;","getName()Ljava/lang/String;",[](VM&vm,Args&a)->Val{ std::string n=a.o(0)->extra?U8(vm.toStr((*a.o(0)->extra)["name"].r)):"Object"; if(n.size()>2&&n[0]=='L') n=n.substr(1,n.size()-2); for(auto&c:n) if(c=='/') c='.'; return R(vm.str(n)); });
  N("Ljava/lang/Class;","getSimpleName()Ljava/lang/String;",[](VM&vm,Args&a)->Val{ std::string n=a.o(0)->extra?U8(vm.toStr((*a.o(0)->extra)["name"].r)):"Object"; size_t p=n.find_last_of("/$"); n=n.substr(p==std::string::npos?0:p+1); if(!n.empty()&&n.back()==';') n.pop_back(); return R(vm.str(n)); });
  // Throwable
  for(auto c:{"Ljava/lang/Throwable;"}){
    N(c,"<init>()V",[](VM&,Args&)->Val{ return Val(); });
    N(c,"<init>(Ljava/lang/String;)V",[](VM&vm,Args&a)->Val{ if(auto t=dynamic_cast<Throwable*>(a.o(0))) t->msg=vm.toStr(a.o(1)); return Val(); });
    N(c,"<init>(Ljava/lang/Throwable;)V",[](VM&vm,Args&a)->Val{ if(auto t=dynamic_cast<Throwable*>(a.o(0))){ t->cause=a.o(1); if(a.o(1)) t->msg=U16(vm.describe(a.o(1))); } return Val(); });
    N(c,"<init>(Ljava/lang/String;Ljava/lang/Throwable;)V",[](VM&vm,Args&a)->Val{ if(auto t=dynamic_cast<Throwable*>(a.o(0))){ t->msg=vm.toStr(a.o(1)); t->cause=a.o(2); } return Val(); });
    N(c,"getMessage()Ljava/lang/String;",[](VM&vm,Args&a)->Val{ auto t=dynamic_cast<Throwable*>(a.o(0)); return t&&!t->msg.empty()?R(vm.str(t->msg)):Val(); });
    N(c,"getLocalizedMessage()Ljava/lang/String;",[](VM&vm,Args&a)->Val{ auto t=dynamic_cast<Throwable*>(a.o(0)); return t&&!t->msg.empty()?R(vm.str(t->msg)):Val(); });
    N(c,"printStackTrace()V",[](VM&vm,Args&a)->Val{ vm.log("menu code error: "+vm.describe(a.o(0))); return Val(); });
    N(c,"getCause()Ljava/lang/Throwable;",[](VM&,Args&a)->Val{ auto t=dynamic_cast<Throwable*>(a.o(0)); return R(t?t->cause:nullptr); });
    N(c,"toString()Ljava/lang/String;",[](VM&vm,Args&a)->Val{ return R(vm.str(vm.describe(a.o(0)))); }); }
  // String
  const std::string SJ="Ljava/lang/String;"; auto str=[](Obj*o)->std::u16string&{ static std::u16string e; auto s=dynamic_cast<Str*>(o); return s?s->s:e; };
  N(SJ,"<init>()V",[](VM&,Args&)->Val{ return Val(); });
  N(SJ,"<init>(Ljava/lang/String;)V",[str](VM&,Args&a)->Val{ ((Str*)a.o(0))->s=str(a.o(1)); return Val(); });
  N(SJ,"<init>([C)V",[](VM&,Args&a)->Val{ Arr* x=(Arr*)a.o(1); auto& s=((Str*)a.o(0))->s; for(auto&v:x->v) s+=(char16_t)asI(v); return Val(); });
  N(SJ,"<init>([B)V",[](VM&,Args&a)->Val{ Arr* x=(Arr*)a.o(1); std::string b; for(auto&v:x->v) b+=(char)asI(v); ((Str*)a.o(0))->s=U16(b); return Val(); });
  N(SJ,"<init>([BLjava/lang/String;)V",[](VM&,Args&a)->Val{ Arr* x=(Arr*)a.o(1); std::string b; for(auto&v:x->v) b+=(char)asI(v); ((Str*)a.o(0))->s=U16(b); return Val(); });
  N(SJ,"<init>([BLjava/nio/charset/Charset;)V",[](VM&,Args&a)->Val{ Arr* x=(Arr*)a.o(1); std::string b; for(auto&v:x->v) b+=(char)asI(v); ((Str*)a.o(0))->s=U16(b); return Val(); });
  N(SJ,"<init>([BII)V",[](VM&,Args&a)->Val{ Arr* x=(Arr*)a.o(1); std::string b; for(s32 i=a.i(2);i<a.i(2)+a.i(3)&&i<(s32)x->v.size();i++) b+=(char)asI(x->v[i]); ((Str*)a.o(0))->s=U16(b); return Val(); });
  N(SJ,"length()I",[str](VM&,Args&a)->Val{ return I((s32)str(a.o(0)).size()); });
  N(SJ,"isEmpty()Z",[str](VM&,Args&a)->Val{ return Z(str(a.o(0)).empty()); });
  N(SJ,"charAt(I)C",[str](VM&vm,Args&a)->Val{ auto&s=str(a.o(0)); s32 i=a.i(1); if(i<0||i>=(s32)s.size()) vm.raise("Ljava/lang/StringIndexOutOfBoundsException;",std::to_string(i)); return I(s[i]); });
  N(SJ,"equals(Ljava/lang/Object;)Z",[](VM&vm,Args&a)->Val{ return Z(vm.eq(a.o(0),a.o(1))); });
  N(SJ,"equalsIgnoreCase(Ljava/lang/String;)Z",[str](VM&,Args&a)->Val{ if(!a.o(1)) return Z(false); auto x=str(a.o(0)),y=str(a.o(1)); if(x.size()!=y.size()) return Z(false); for(size_t i=0;i<x.size();i++) if(towlower(x[i])!=towlower(y[i])) return Z(false); return Z(true); });
  N(SJ,"contentEquals(Ljava/lang/CharSequence;)Z",[](VM&vm,Args&a)->Val{ return Z(vm.toStr(a.o(0))==vm.toStr(a.o(1))); });
  N(SJ,"hashCode()I",[](VM&vm,Args&a)->Val{ return I(vm.hash(a.o(0))); });
  N(SJ,"toString()Ljava/lang/String;",[](VM&,Args&a)->Val{ return R(a.o(0)); });
  N(SJ,"intern()Ljava/lang/String;",[](VM&,Args&a)->Val{ return R(a.o(0)); });
  N(SJ,"trim()Ljava/lang/String;",[str](VM&vm,Args&a)->Val{ auto s=str(a.o(0)); size_t b=0,e=s.size(); while(b<e&&s[b]<=' ') b++; while(e>b&&s[e-1]<=' ') e--; return R(vm.str(s.substr(b,e-b))); });
  N(SJ,"contains(Ljava/lang/CharSequence;)Z",[str](VM&vm,Args&a)->Val{ return Z(str(a.o(0)).find(vm.toStr(a.o(1)))!=std::u16string::npos); });
  N(SJ,"startsWith(Ljava/lang/String;)Z",[str](VM&,Args&a)->Val{ return Z(str(a.o(0)).rfind(str(a.o(1)),0)==0); });
  N(SJ,"startsWith(Ljava/lang/String;I)Z",[str](VM&,Args&a)->Val{ auto&s=str(a.o(0)); s32 o=a.i(2); return Z(o>=0&&o<=(s32)s.size()&&s.compare(o,str(a.o(1)).size(),str(a.o(1)))==0); });
  N(SJ,"endsWith(Ljava/lang/String;)Z",[str](VM&,Args&a)->Val{ auto&s=str(a.o(0)); auto&t=str(a.o(1)); return Z(s.size()>=t.size()&&s.compare(s.size()-t.size(),t.size(),t)==0); });
  N(SJ,"indexOf(Ljava/lang/String;)I",[str](VM&,Args&a)->Val{ size_t p=str(a.o(0)).find(str(a.o(1))); return I(p==std::u16string::npos?-1:(s32)p); });
  N(SJ,"indexOf(Ljava/lang/String;I)I",[str](VM&,Args&a)->Val{ size_t p=str(a.o(0)).find(str(a.o(1)),std::max(0,a.i(2))); return I(p==std::u16string::npos?-1:(s32)p); });
  N(SJ,"indexOf(I)I",[str](VM&,Args&a)->Val{ size_t p=str(a.o(0)).find((char16_t)a.i(1)); return I(p==std::u16string::npos?-1:(s32)p); });
  N(SJ,"indexOf(II)I",[str](VM&,Args&a)->Val{ size_t p=str(a.o(0)).find((char16_t)a.i(1),std::max(0,a.i(2))); return I(p==std::u16string::npos?-1:(s32)p); });
  N(SJ,"lastIndexOf(Ljava/lang/String;)I",[str](VM&,Args&a)->Val{ size_t p=str(a.o(0)).rfind(str(a.o(1))); return I(p==std::u16string::npos?-1:(s32)p); });
  N(SJ,"lastIndexOf(I)I",[str](VM&,Args&a)->Val{ size_t p=str(a.o(0)).rfind((char16_t)a.i(1)); return I(p==std::u16string::npos?-1:(s32)p); });
  N(SJ,"substring(I)Ljava/lang/String;",[str](VM&vm,Args&a)->Val{ auto&s=str(a.o(0)); s32 b=a.i(1); if(b<0||b>(s32)s.size()) vm.raise("Ljava/lang/StringIndexOutOfBoundsException;",std::to_string(b)); return R(vm.str(s.substr(b))); });
  N(SJ,"substring(II)Ljava/lang/String;",[str](VM&vm,Args&a)->Val{ auto&s=str(a.o(0)); s32 b=a.i(1),e=a.i(2); if(b<0||e>(s32)s.size()||b>e) vm.raise("Ljava/lang/StringIndexOutOfBoundsException;",std::to_string(b)+","+std::to_string(e)); return R(vm.str(s.substr(b,e-b))); });
  N(SJ,"subSequence(II)Ljava/lang/CharSequence;",[str](VM&vm,Args&a)->Val{ auto&s=str(a.o(0)); s32 b=a.i(1),e=a.i(2); if(b<0||e>(s32)s.size()||b>e) vm.raise("Ljava/lang/StringIndexOutOfBoundsException;"); return R(vm.str(s.substr(b,e-b))); });
  N(SJ,"replace(Ljava/lang/CharSequence;Ljava/lang/CharSequence;)Ljava/lang/String;",[str](VM&vm,Args&a)->Val{ std::u16string s=str(a.o(0)),f=vm.toStr(a.o(1)),t=vm.toStr(a.o(2)); if(f.empty()) return R(a.o(0)); std::u16string o; size_t p=0; for(;;){ size_t q=s.find(f,p); if(q==std::u16string::npos){ o+=s.substr(p); break; } o+=s.substr(p,q-p)+t; p=q+f.size(); } return R(vm.str(o)); });
  N(SJ,"replace(CC)Ljava/lang/String;",[str](VM&vm,Args&a)->Val{ std::u16string s=str(a.o(0)); for(auto&c:s) if(c==(char16_t)a.i(1)) c=(char16_t)a.i(2); return R(vm.str(s)); });
  N(SJ,"replaceAll(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;",[str](VM&vm,Args&a)->Val{ std::u16string s=str(a.o(0)),f=str(a.o(1)),t=str(a.o(2)); std::u16string lit; for(size_t i=0;i<f.size();i++){ if(f[i]=='\\'&&i+1<f.size()) lit+=f[++i]; else lit+=f[i]; } if(lit.empty()) return R(a.o(0)); std::u16string o; size_t p=0; for(;;){ size_t q=s.find(lit,p); if(q==std::u16string::npos){ o+=s.substr(p); break; } o+=s.substr(p,q-p)+t; p=q+lit.size(); } return R(vm.str(o)); });
  N(SJ,"split(Ljava/lang/String;)[Ljava/lang/String;",[str](VM&vm,Args&a)->Val{ auto parts=jsplit(str(a.o(0)),str(a.o(1))); Arr* x=vm.arr("[Ljava/lang/String;",parts.size()); for(size_t i=0;i<parts.size();i++) x->v[i]=R(vm.str(parts[i])); return R(x); });
  N(SJ,"toLowerCase()Ljava/lang/String;",[str](VM&vm,Args&a)->Val{ auto s=str(a.o(0)); for(auto&c:s) c=(char16_t)towlower(c); return R(vm.str(s)); });
  N(SJ,"toUpperCase()Ljava/lang/String;",[str](VM&vm,Args&a)->Val{ auto s=str(a.o(0)); for(auto&c:s) c=(char16_t)towupper(c); return R(vm.str(s)); });
  N(SJ,"toCharArray()[C",[str](VM&vm,Args&a)->Val{ auto&s=str(a.o(0)); Arr* x=vm.arr("[C",s.size()); for(size_t i=0;i<s.size();i++) x->v[i]=I(s[i]); return R(x); });
  auto bytes=[str](VM&vm,Args&a)->Val{ std::string b=U8(str(a.o(0))); Arr* x=vm.arr("[B",b.size()); for(size_t i=0;i<b.size();i++) x->v[i]=I((s8)b[i]); return R(x); };
  N(SJ,"getBytes()[B",bytes);
  N(SJ,"getBytes(Ljava/lang/String;)[B",[str,bytes](VM&vm,Args&a)->Val{ std::string cs=U8(vm.toStr(a.o(1))); for(auto&c:cs) c=(char)tolower(c); if(cs!="utf-16le") return bytes(vm,a); auto&s=str(a.o(0)); Arr* x=vm.arr("[B",s.size()*2); for(size_t i=0;i<s.size();i++){ x->v[i*2]=I((s8)(s[i]&255)); x->v[i*2+1]=I((s8)(s[i]>>8)); } return R(x); }); N(SJ,"getBytes(Ljava/nio/charset/Charset;)[B",bytes);
  N(SJ,"concat(Ljava/lang/String;)Ljava/lang/String;",[str](VM&vm,Args&a)->Val{ return R(vm.str(str(a.o(0))+str(a.o(1)))); });
  N(SJ,"compareTo(Ljava/lang/String;)I",[str](VM&,Args&a)->Val{ auto&x=str(a.o(0)); auto&y=str(a.o(1)); return I(x<y?-1:x>y?1:0); });
  N(SJ,"matches(Ljava/lang/String;)Z",[str](VM&vm,Args&a)->Val{ auto re=str(a.o(1)); auto s=str(a.o(0)); if(re==u"\\d+"||re==u"[0-9]+"){ if(s.empty()) return Z(false); for(char16_t c:s) if(c<'0'||c>'9') return Z(false); return Z(true); } if(re==u"-?\\d+"){ size_t i=(!s.empty()&&s[0]=='-')?1:0; if(i>=s.size()) return Z(false); for(;i<s.size();i++) if(s[i]<'0'||s[i]>'9') return Z(false); return Z(true); } vm.warn("String.matches pattern not supported: "+U8(re)); return Z(false); });
  N(SJ,"format(Ljava/lang/String;[Ljava/lang/Object;)Ljava/lang/String;",[str](VM&vm,Args&a)->Val{ return R(vm.str(jformat(vm,str(a.o(0)),(Arr*)a.o(1)))); });
  N(SJ,"format(Ljava/util/Locale;Ljava/lang/String;[Ljava/lang/Object;)Ljava/lang/String;",[str](VM&vm,Args&a)->Val{ return R(vm.str(jformat(vm,str(a.o(1)),(Arr*)a.o(2)))); });
  N(SJ,"valueOf(Ljava/lang/Object;)Ljava/lang/String;",[](VM&vm,Args&a)->Val{ return R(vm.str(vm.toStr(a.o(0)))); });
  for(auto t:{'I','J','F','D','Z','C'}){ std::string d=std::string("valueOf(")+t+")Ljava/lang/String;"; N(SJ,d,[t](VM&vm,Args&a)->Val{ return R(vm.str(vm.valStr(a.v[0],t))); }); }
  N(SJ,"valueOf([C)Ljava/lang/String;",[](VM&vm,Args&a)->Val{ std::u16string s; for(auto&v:((Arr*)a.o(0))->v) s+=(char16_t)asI(v); return R(vm.str(s)); });
  N(SJ,"join(Ljava/lang/CharSequence;[Ljava/lang/CharSequence;)Ljava/lang/String;",[](VM&vm,Args&a)->Val{ std::u16string o,sep=vm.toStr(a.o(0)); Arr* x=(Arr*)a.o(1); for(size_t i=0;i<x->v.size();i++){ if(i) o+=sep; o+=vm.toStr(x->v[i].r); } return R(vm.str(o)); });
  N(SJ,"join(Ljava/lang/CharSequence;Ljava/lang/Iterable;)Ljava/lang/String;",[](VM&vm,Args&a)->Val{ std::u16string o,sep=vm.toStr(a.o(0)); auto l=dynamic_cast<ListO*>(a.o(1)); if(l) for(size_t i=0;i<l->v.size();i++){ if(i) o+=sep; o+=vm.toStr(l->v[i]); } return R(vm.str(o)); });
  // StringBuffer / StringBuilder (kept as a Str)
  for(auto SB:{"Ljava/lang/StringBuffer;","Ljava/lang/StringBuilder;"}){ std::string sb=SB;
    N(sb,"<init>()V",[](VM&,Args&)->Val{ return Val(); }); N(sb,"<init>(I)V",[](VM&,Args&)->Val{ return Val(); });
    N(sb,"<init>(Ljava/lang/String;)V",[](VM&vm,Args&a)->Val{ ((Str*)a.o(0))->s=vm.toStr(a.o(1)); return Val(); });
    N(sb,"<init>(Ljava/lang/CharSequence;)V",[](VM&vm,Args&a)->Val{ ((Str*)a.o(0))->s=vm.toStr(a.o(1)); return Val(); });
    for(auto t:{'I','J','F','D','Z','C'}){ N(sb,std::string("append(")+t+")"+sb,[t](VM&vm,Args&a)->Val{ ((Str*)a.o(0))->s+=vm.valStr(a.v[1],t); return R(a.o(0)); }); }
    for(auto d:{"Ljava/lang/String;","Ljava/lang/Object;","Ljava/lang/CharSequence;","Ljava/lang/StringBuffer;"}) N(sb,std::string("append(")+d+")"+sb,[](VM&vm,Args&a)->Val{ ((Str*)a.o(0))->s+=vm.toStr(a.o(1)); return R(a.o(0)); });
    N(sb,"append([C)"+sb,[](VM&,Args&a)->Val{ for(auto&v:((Arr*)a.o(1))->v) ((Str*)a.o(0))->s+=(char16_t)asI(v); return R(a.o(0)); });
    N(sb,"toString()Ljava/lang/String;",[](VM&vm,Args&a)->Val{ return R(vm.str(((Str*)a.o(0))->s)); });
    N(sb,"length()I",[](VM&,Args&a)->Val{ return I((s32)((Str*)a.o(0))->s.size()); });
    N(sb,"setLength(I)V",[](VM&,Args&a)->Val{ ((Str*)a.o(0))->s.resize(std::max(0,a.i(1))); return Val(); });
    N(sb,"reverse()"+sb,[](VM&,Args&a)->Val{ auto&s=((Str*)a.o(0))->s; std::reverse(s.begin(),s.end()); return R(a.o(0)); });
    N(sb,"insert(ILjava/lang/String;)"+sb,[](VM&vm,Args&a)->Val{ auto&s=((Str*)a.o(0))->s; s.insert(std::min<size_t>(s.size(),a.i(1)),vm.toStr(a.o(2))); return R(a.o(0)); });
    N(sb,"deleteCharAt(I)"+sb,[](VM&,Args&a)->Val{ auto&s=((Str*)a.o(0))->s; if(a.i(1)>=0&&a.i(1)<(s32)s.size()) s.erase(a.i(1),1); return R(a.o(0)); });
    N(sb,"delete(II)"+sb,[](VM&,Args&a)->Val{ auto&s=((Str*)a.o(0))->s; s32 b=std::max(0,a.i(1)),e=std::min((s32)s.size(),a.i(2)); if(b<e) s.erase(b,e-b); return R(a.o(0)); });
    N(sb,"charAt(I)C",[](VM&,Args&a)->Val{ auto&s=((Str*)a.o(0))->s; return I(a.i(1)>=0&&a.i(1)<(s32)s.size()?s[a.i(1)]:0); }); }
  // boxes
  auto boxN=[&](const char*cls,char t,const char*prim){ std::string c=cls; std::string P(1,t);
    N(c,std::string("valueOf(")+t+")"+c,[c](VM&vm,Args&a)->Val{ return R(box(vm,c.c_str(),a.v[0])); });
    N(c,"<init>("+P+")V",[](VM&,Args&a)->Val{ ((Box*)a.o(0))->v=a.v[1]; return Val(); });
    N(c,std::string(prim)+"Value()"+P,[](VM&,Args&a)->Val{ return ((Box*)a.o(0))->v; });
    N(c,"toString()Ljava/lang/String;",[t](VM&vm,Args&a)->Val{ return R(vm.str(vm.valStr(((Box*)a.o(0))->v,t))); });
    N(c,"toString("+P+")Ljava/lang/String;",[t](VM&vm,Args&a)->Val{ return R(vm.str(vm.valStr(a.v[0],t))); });
    N(c,"equals(Ljava/lang/Object;)Z",[](VM&vm,Args&a)->Val{ return Z(vm.eq(a.o(0),a.o(1))); });
    N(c,"hashCode()I",[](VM&vm,Args&a)->Val{ return I(vm.hash(a.o(0))); });
    for(auto o:{"intValue()I","longValue()J","floatValue()F","doubleValue()D","shortValue()S","byteValue()B"}){ std::string os=o; char to=os[os.size()-1]; N(c,os,[t,to](VM&,Args&a)->Val{ Val v=((Box*)a.o(0))->v; double d=t=='F'?asF(v):t=='D'?asD(v):t=='J'?(double)asJ(v):(double)asI(v); s64 l=t=='J'?asJ(v):t=='F'||t=='D'?(s64)d:asI(v); switch(to){ case 'I': return I((s32)l); case 'J': return J(l); case 'F': return F((float)d); case 'D': return DV(d); case 'S': return I((s16)l); default: return I((s8)l); } }); } };
  boxN("Ljava/lang/Integer;",'I',"int"); boxN("Ljava/lang/Long;",'J',"long"); boxN("Ljava/lang/Float;",'F',"float"); boxN("Ljava/lang/Double;",'D',"double"); boxN("Ljava/lang/Boolean;",'Z',"boolean"); boxN("Ljava/lang/Character;",'C',"char"); boxN("Ljava/lang/Short;",'S',"short"); boxN("Ljava/lang/Byte;",'B',"byte");
  auto pInt=[](VM&vm,Obj*s,int radix)->s64{ s64 v; std::u16string t=vm.toStr(s); if(!s||!parseLong(t,radix,v)) vm.raise("Ljava/lang/NumberFormatException;","For input string: \""+U8(t)+"\""); return v; };
  N("Ljava/lang/Integer;","parseInt(Ljava/lang/String;)I",[pInt](VM&vm,Args&a)->Val{ s64 v=pInt(vm,a.o(0),10); if(v<INT32_MIN||v>INT32_MAX) vm.raise("Ljava/lang/NumberFormatException;","out of range"); return I((s32)v); });
  N("Ljava/lang/Integer;","parseInt(Ljava/lang/String;I)I",[pInt](VM&vm,Args&a)->Val{ return I((s32)pInt(vm,a.o(0),a.i(1))); });
  N("Ljava/lang/Integer;","valueOf(Ljava/lang/String;)Ljava/lang/Integer;",[pInt](VM&vm,Args&a)->Val{ return R(boxI(vm,(s32)pInt(vm,a.o(0),10))); });
  N("Ljava/lang/Integer;","decode(Ljava/lang/String;)Ljava/lang/Integer;",[pInt](VM&vm,Args&a)->Val{ std::u16string s=vm.toStr(a.o(0)); if(s.rfind(u"0x",0)==0||s.rfind(u"0X",0)==0) return R(boxI(vm,(s32)pInt(vm,vm.str(s.substr(2)),16))); if(s.rfind(u"#",0)==0) return R(boxI(vm,(s32)pInt(vm,vm.str(s.substr(1)),16))); return R(boxI(vm,(s32)pInt(vm,a.o(0),10))); });
  N("Ljava/lang/Integer;","toHexString(I)Ljava/lang/String;",[](VM&vm,Args&a)->Val{ char b[16]; snprintf(b,16,"%x",(u32)a.i(0)); return R(vm.str(b)); });
  N("Ljava/lang/Integer;","toBinaryString(I)Ljava/lang/String;",[](VM&vm,Args&a)->Val{ u32 v=(u32)a.i(0); std::string s; do{ s=char('0'+(v&1))+s; v>>=1; } while(v); return R(vm.str(s)); });
  N("Ljava/lang/Integer;","compare(II)I",[](VM&,Args&a)->Val{ return I(a.i(0)<a.i(1)?-1:a.i(0)>a.i(1)?1:0); });
  N("Ljava/lang/Long;","parseLong(Ljava/lang/String;)J",[pInt](VM&vm,Args&a)->Val{ return J(pInt(vm,a.o(0),10)); });
  N("Ljava/lang/Long;","parseLong(Ljava/lang/String;I)J",[pInt](VM&vm,Args&a)->Val{ return J(pInt(vm,a.o(0),a.i(1))); });
  N("Ljava/lang/Long;","valueOf(Ljava/lang/String;)Ljava/lang/Long;",[pInt](VM&vm,Args&a)->Val{ return R(box(vm,"Ljava/lang/Long;",J(pInt(vm,a.o(0),10)))); });
  N("Ljava/lang/Long;","toHexString(J)Ljava/lang/String;",[](VM&vm,Args&a)->Val{ char b[24]; snprintf(b,24,"%llx",(unsigned long long)a.l(0)); return R(vm.str(b)); });
  auto pD=[](VM&vm,Obj*s)->double{ double d; std::u16string t=vm.toStr(s); if(!s) vm.raise("Ljava/lang/NullPointerException;"); if(!parseDouble(t,d)) vm.raise("Ljava/lang/NumberFormatException;","For input string: \""+U8(t)+"\""); return d; };
  N("Ljava/lang/Float;","parseFloat(Ljava/lang/String;)F",[pD](VM&vm,Args&a)->Val{ return F((float)pD(vm,a.o(0))); });
  N("Ljava/lang/Float;","valueOf(Ljava/lang/String;)Ljava/lang/Float;",[pD](VM&vm,Args&a)->Val{ return R(box(vm,"Ljava/lang/Float;",F((float)pD(vm,a.o(0))))); });
  N("Ljava/lang/Float;","isNaN(F)Z",[](VM&,Args&a)->Val{ return Z(std::isnan(a.f(0))); });
  N("Ljava/lang/Float;","floatToIntBits(F)I",[](VM&,Args&a)->Val{ return I(a.i(0)); }); N("Ljava/lang/Float;","floatToRawIntBits(F)I",[](VM&,Args&a)->Val{ return I(a.i(0)); }); N("Ljava/lang/Float;","intBitsToFloat(I)F",[](VM&,Args&a)->Val{ return I(a.i(0)); });
  N("Ljava/lang/Float;","compare(FF)I",[](VM&,Args&a)->Val{ return I(a.f(0)<a.f(1)?-1:a.f(0)>a.f(1)?1:0); });
  N("Ljava/lang/Double;","parseDouble(Ljava/lang/String;)D",[pD](VM&vm,Args&a)->Val{ return DV(pD(vm,a.o(0))); });
  N("Ljava/lang/Double;","valueOf(Ljava/lang/String;)Ljava/lang/Double;",[pD](VM&vm,Args&a)->Val{ return R(box(vm,"Ljava/lang/Double;",DV(pD(vm,a.o(0))))); });
  N("Ljava/lang/Double;","isNaN(D)Z",[](VM&,Args&a)->Val{ return Z(std::isnan(a.d(0))); });
  N("Ljava/lang/Boolean;","parseBoolean(Ljava/lang/String;)Z",[](VM&vm,Args&a)->Val{ auto s=vm.toStr(a.o(0)); for(auto&c:s) c=(char16_t)towlower(c); return Z(s==u"true"); });
  N("Ljava/lang/Boolean;","valueOf(Ljava/lang/String;)Ljava/lang/Boolean;",[](VM&vm,Args&a)->Val{ auto s=vm.toStr(a.o(0)); for(auto&c:s) c=(char16_t)towlower(c); return R(box(vm,"Ljava/lang/Boolean;",Z(s==u"true"))); });
  ST("Ljava/lang/Boolean;","TRUE",[&vm]{ return R(box(vm,"Ljava/lang/Boolean;",Z(true))); }); ST("Ljava/lang/Boolean;","FALSE",[&vm]{ return R(box(vm,"Ljava/lang/Boolean;",Z(false))); });
  N("Ljava/lang/Character;","isDigit(C)Z",[](VM&,Args&a)->Val{ return Z(a.i(0)>='0'&&a.i(0)<='9'); });
  N("Ljava/lang/Character;","isLetter(C)Z",[](VM&,Args&a)->Val{ return Z(iswalpha(a.i(0))); });
  N("Ljava/lang/Character;","isWhitespace(C)Z",[](VM&,Args&a)->Val{ return Z(iswspace(a.i(0))); });
  // Math, System, Thread
  N("Ljava/lang/Math;","abs(I)I",[](VM&,Args&a)->Val{ return I(std::abs(a.i(0))); }); N("Ljava/lang/Math;","abs(F)F",[](VM&,Args&a)->Val{ return F(fabsf(a.f(0))); }); N("Ljava/lang/Math;","abs(D)D",[](VM&,Args&a)->Val{ return DV(fabs(a.d(0))); }); N("Ljava/lang/Math;","abs(J)J",[](VM&,Args&a)->Val{ return J(std::llabs(a.l(0))); });
  N("Ljava/lang/Math;","max(II)I",[](VM&,Args&a)->Val{ return I(std::max(a.i(0),a.i(1))); }); N("Ljava/lang/Math;","min(II)I",[](VM&,Args&a)->Val{ return I(std::min(a.i(0),a.i(1))); });
  N("Ljava/lang/Math;","max(FF)F",[](VM&,Args&a)->Val{ return F(std::max(a.f(0),a.f(1))); }); N("Ljava/lang/Math;","min(FF)F",[](VM&,Args&a)->Val{ return F(std::min(a.f(0),a.f(1))); });
  N("Ljava/lang/Math;","max(DD)D",[](VM&,Args&a)->Val{ return DV(std::max(a.d(0),a.d(1))); }); N("Ljava/lang/Math;","min(DD)D",[](VM&,Args&a)->Val{ return DV(std::min(a.d(0),a.d(1))); });
  N("Ljava/lang/Math;","max(JJ)J",[](VM&,Args&a)->Val{ return J(std::max(a.l(0),a.l(1))); }); N("Ljava/lang/Math;","min(JJ)J",[](VM&,Args&a)->Val{ return J(std::min(a.l(0),a.l(1))); });
  N("Ljava/lang/Math;","round(F)I",[](VM&,Args&a)->Val{ return I((s32)floorf(a.f(0)+0.5f)); }); N("Ljava/lang/Math;","round(D)J",[](VM&,Args&a)->Val{ return J((s64)floor(a.d(0)+0.5)); });
  N("Ljava/lang/Math;","floor(D)D",[](VM&,Args&a)->Val{ return DV(floor(a.d(0))); }); N("Ljava/lang/Math;","ceil(D)D",[](VM&,Args&a)->Val{ return DV(ceil(a.d(0))); }); N("Ljava/lang/Math;","sqrt(D)D",[](VM&,Args&a)->Val{ return DV(sqrt(a.d(0))); }); N("Ljava/lang/Math;","pow(DD)D",[](VM&,Args&a)->Val{ return DV(pow(a.d(0),a.d(1))); });
  N("Ljava/lang/Math;","random()D",[](VM&,Args&)->Val{ static std::mt19937 g(1234); return DV(std::uniform_real_distribution<double>(0,1)(g)); });
  N("Ljava/lang/Math;","sin(D)D",[](VM&,Args&a)->Val{ return DV(sin(a.d(0))); }); N("Ljava/lang/Math;","cos(D)D",[](VM&,Args&a)->Val{ return DV(cos(a.d(0))); }); N("Ljava/lang/Math;","toRadians(D)D",[](VM&,Args&a)->Val{ return DV(a.d(0)*3.14159265358979/180); });
  N("Ljava/lang/System;","currentTimeMillis()J",[](VM&,Args&)->Val{ FILETIME ft; GetSystemTimeAsFileTime(&ft); u64 t=((u64)ft.dwHighDateTime<<32)|ft.dwLowDateTime; return J((s64)(t/10000-11644473600000ULL)); });
  N("Ljava/lang/System;","nanoTime()J",[](VM&,Args&)->Val{ return J((s64)(nowMs()*1e6)); });
  N("Ljava/lang/System;","arraycopy(Ljava/lang/Object;ILjava/lang/Object;II)V",[](VM&vm,Args&a)->Val{ Arr* s=(Arr*)a.o(0); Arr* d=(Arr*)a.o(2); s32 sp=a.i(1),dp=a.i(3),n=a.i(4); if(!s||!d) vm.raise("Ljava/lang/NullPointerException;"); if(sp<0||dp<0||n<0||sp+n>(s32)s->v.size()||dp+n>(s32)d->v.size()) vm.raise("Ljava/lang/ArrayIndexOutOfBoundsException;"); std::vector<Val> t(s->v.begin()+sp,s->v.begin()+sp+n); std::copy(t.begin(),t.end(),d->v.begin()+dp); return Val(); });
  N("Ljava/lang/System;","getProperty(Ljava/lang/String;)Ljava/lang/String;",[](VM&,Args&)->Val{ return Val(); });
  N("Ljava/lang/System;","gc()V",[](VM&,Args&)->Val{ return Val(); });
  ST("Ljava/lang/System;","out",[&vm]{ return R(vm.newObj("Ljava/io/PrintStream;")); }); ST("Ljava/lang/System;","err",[&vm]{ return R(vm.newObj("Ljava/io/PrintStream;")); });
  for(auto d:{"println(Ljava/lang/String;)V","println(Ljava/lang/Object;)V","print(Ljava/lang/String;)V"}) N("Ljava/io/PrintStream;",d,[](VM&,Args&)->Val{ return Val(); });
  N("Ljava/lang/Thread;","<init>()V",[](VM&,Args&)->Val{ return Val(); });
  N("Ljava/lang/Thread;","<init>(Ljava/lang/Runnable;)V",[](VM&vm,Args&a)->Val{ if(!a.o(0)->extra) a.o(0)->extra=new std::map<std::string,Val>; (*a.o(0)->extra)["target"]=R(a.o(1)); (void)vm; return Val(); });
  N("Ljava/lang/Thread;","start()V",[](VM&vm,Args&a)->Val{ Obj* t=a.o(0); Obj* r=t->extra&&t->extra->count("target")?(*t->extra)["target"].r:t; startThread(vm,r); return Val(); });
  N("Ljava/lang/Thread;","run()V",[](VM&vm,Args&a)->Val{ Obj* t=a.o(0); if(t->extra&&t->extra->count("target")) vm.callVirtual((*t->extra)["target"].r,"run","()V",{}); return Val(); });
  N("Ljava/lang/Thread;","sleep(J)V",[](VM&,Args&a)->Val{ coSleep((double)a.l(0)); return Val(); });
  N("Ljava/lang/Thread;","interrupt()V",[](VM&,Args&)->Val{ return Val(); }); N("Ljava/lang/Thread;","isInterrupted()Z",[](VM&,Args&)->Val{ return Z(false); }); N("Ljava/lang/Thread;","interrupted()Z",[](VM&,Args&)->Val{ return Z(false); });
  N("Ljava/lang/Thread;","setDaemon(Z)V",[](VM&,Args&)->Val{ return Val(); }); N("Ljava/lang/Thread;","setPriority(I)V",[](VM&,Args&)->Val{ return Val(); }); N("Ljava/lang/Thread;","join()V",[](VM&,Args&)->Val{ return Val(); });
  N("Ljava/lang/Thread;","currentThread()Ljava/lang/Thread;",[](VM&vm,Args&)->Val{ static Obj* t=vm.newObj("Ljava/lang/Thread;"); return R(t); });
  // Enum
  N("Ljava/lang/Enum;","<init>(Ljava/lang/String;I)V",[](VM&,Args&a)->Val{ Obj*o=a.o(0); if(!o->extra) o->extra=new std::map<std::string,Val>; (*o->extra)["name"]=R(a.o(1)); (*o->extra)["ordinal"]=a.v[2]; return Val(); });
  N("Ljava/lang/Enum;","name()Ljava/lang/String;",[](VM&,Args&a)->Val{ return a.o(0)->extra?(*a.o(0)->extra)["name"]:Val(); });
  N("Ljava/lang/Enum;","toString()Ljava/lang/String;",[](VM&,Args&a)->Val{ return a.o(0)->extra?(*a.o(0)->extra)["name"]:Val(); });
  N("Ljava/lang/Enum;","ordinal()I",[](VM&,Args&a)->Val{ return a.o(0)->extra?(*a.o(0)->extra)["ordinal"]:I(0); });
  N("Ljava/lang/Enum;","equals(Ljava/lang/Object;)Z",[](VM&,Args&a)->Val{ return Z(a.o(0)==a.o(1)); });
  N("Ljava/lang/Enum;","hashCode()I",[](VM&,Args&a)->Val{ return I((s32)(intptr_t)a.o(0)); });
  N("Ljava/lang/Enum;","valueOf(Ljava/lang/Class;Ljava/lang/String;)Ljava/lang/Enum;",[](VM&vm,Args&a)->Val{ std::string cn=U8(vm.toStr((*a.o(0)->extra)["name"].r)); Klass*k=vm.find(cn); vm.initClass(k); for(auto&s:k->statics) if(s.second.r&&s.second.r->k==k&&s.second.r->extra&&vm.toStr((*s.second.r->extra)["name"].r)==vm.toStr(a.o(1))) return s.second; vm.raise("Ljava/lang/IllegalArgumentException;","no enum constant"); });
  // ================= java.util =================
  const std::string AL="Ljava/util/ArrayList;"; auto L=[](Obj*o){ return dynamic_cast<ListO*>(o); };
  for(auto d:{"<init>()V","<init>(I)V"}) N(AL,d,[](VM&,Args&)->Val{ return Val(); });
  N(AL,"<init>(Ljava/util/Collection;)V",[L](VM&,Args&a)->Val{ if(auto s=L(a.o(1))) L(a.o(0))->v=s->v; else if(auto m=dynamic_cast<MapO*>(a.o(1))) for(auto&e:m->v) L(a.o(0))->v.push_back(e.second); return Val(); });
  auto lAdd=[L](VM&vm,Args&a)->Val{ auto l=L(a.o(0)); if(vm.isA(a.o(0),"Ljava/util/HashSet;")) for(Obj* x:l->v) if(vm.eq(x,a.o(1))) return Z(false); l->v.push_back(a.o(1)); return Z(true); };
  N(AL,"add(Ljava/lang/Object;)Z",lAdd); N(AL,"addElement(Ljava/lang/Object;)V",lAdd); N(AL,"addLast(Ljava/lang/Object;)V",lAdd);
  N(AL,"add(ILjava/lang/Object;)V",[L](VM&vm,Args&a)->Val{ auto l=L(a.o(0)); s32 i=a.i(1); if(i<0||i>(s32)l->v.size()) vm.raise("Ljava/lang/IndexOutOfBoundsException;"); l->v.insert(l->v.begin()+i,a.o(2)); return Val(); });
  N(AL,"addAll(Ljava/util/Collection;)Z",[L](VM&,Args&a)->Val{ auto l=L(a.o(0)); if(auto s=L(a.o(1))) for(Obj*x:s->v) l->v.push_back(x); return Z(true); });
  auto lGet=[L](VM&vm,Args&a)->Val{ auto l=L(a.o(0)); s32 i=a.i(1); if(i<0||i>=(s32)l->v.size()) vm.raise("Ljava/lang/IndexOutOfBoundsException;","Index: "+std::to_string(i)+", Size: "+std::to_string(l->v.size())); return R(l->v[i]); };
  N(AL,"get(I)Ljava/lang/Object;",lGet); N(AL,"elementAt(I)Ljava/lang/Object;",lGet);
  N(AL,"set(ILjava/lang/Object;)Ljava/lang/Object;",[L](VM&vm,Args&a)->Val{ auto l=L(a.o(0)); s32 i=a.i(1); if(i<0||i>=(s32)l->v.size()) vm.raise("Ljava/lang/IndexOutOfBoundsException;"); Obj* o=l->v[i]; l->v[i]=a.o(2); return R(o); });
  N(AL,"size()I",[L](VM&,Args&a)->Val{ return I((s32)L(a.o(0))->v.size()); });
  N(AL,"isEmpty()Z",[L](VM&,Args&a)->Val{ return Z(L(a.o(0))->v.empty()); });
  N(AL,"clear()V",[L](VM&,Args&a)->Val{ L(a.o(0))->v.clear(); return Val(); }); N(AL,"removeAllElements()V",[L](VM&,Args&a)->Val{ L(a.o(0))->v.clear(); return Val(); });
  N(AL,"remove(I)Ljava/lang/Object;",[L](VM&vm,Args&a)->Val{ auto l=L(a.o(0)); s32 i=a.i(1); if(i<0||i>=(s32)l->v.size()) vm.raise("Ljava/lang/IndexOutOfBoundsException;"); Obj* o=l->v[i]; l->v.erase(l->v.begin()+i); return R(o); });
  N(AL,"remove(Ljava/lang/Object;)Z",[L](VM&vm,Args&a)->Val{ auto l=L(a.o(0)); for(size_t i=0;i<l->v.size();i++) if(vm.eq(l->v[i],a.o(1))){ l->v.erase(l->v.begin()+i); return Z(true); } return Z(false); });
  N(AL,"contains(Ljava/lang/Object;)Z",[L](VM&vm,Args&a)->Val{ for(Obj*x:L(a.o(0))->v) if(vm.eq(x,a.o(1))) return Z(true); return Z(false); });
  N(AL,"indexOf(Ljava/lang/Object;)I",[L](VM&vm,Args&a)->Val{ auto l=L(a.o(0)); for(size_t i=0;i<l->v.size();i++) if(vm.eq(l->v[i],a.o(1))) return I((s32)i); return I(-1); });
  N(AL,"iterator()Ljava/util/Iterator;",[L](VM&vm,Args&a)->Val{ Iter* it=new Iter; it->k=vm.find("Ljava/util/Iterator;"); it->v=L(a.o(0))->v; return R(it); });
  N(AL,"toArray()[Ljava/lang/Object;",[L](VM&vm,Args&a)->Val{ auto l=L(a.o(0)); Arr* x=vm.arr("[Ljava/lang/Object;",l->v.size()); for(size_t i=0;i<l->v.size();i++) x->v[i]=R(l->v[i]); return R(x); });
  N(AL,"toArray([Ljava/lang/Object;)[Ljava/lang/Object;",[L](VM&vm,Args&a)->Val{ auto l=L(a.o(0)); Arr* t=(Arr*)a.o(1); Arr* x=vm.arr(t?t->type:"[Ljava/lang/Object;",l->v.size()); for(size_t i=0;i<l->v.size();i++) x->v[i]=R(l->v[i]); return R(x); });
  N(AL,"toString()Ljava/lang/String;",[L](VM&vm,Args&a)->Val{ std::u16string s=u"["; auto l=L(a.o(0)); for(size_t i=0;i<l->v.size();i++){ if(i) s+=u", "; s+=vm.toStr(l->v[i]); } return R(vm.str(s+u"]")); });
  N("Ljava/util/Iterator;","hasNext()Z",[](VM&,Args&a)->Val{ auto it=(Iter*)a.o(0); return Z(it->i<it->v.size()); });
  N("Ljava/util/Iterator;","next()Ljava/lang/Object;",[](VM&vm,Args&a)->Val{ auto it=(Iter*)a.o(0); if(it->i>=it->v.size()) vm.raise("Ljava/util/NoSuchElementException;"); return R(it->v[it->i++]); });
  N("Ljava/util/Iterator;","remove()V",[](VM&,Args&)->Val{ return Val(); });
  const std::string HM="Ljava/util/HashMap;"; auto M=[](Obj*o){ return dynamic_cast<MapO*>(o); };
  for(auto d:{"<init>()V","<init>(I)V","<init>(IF)V","<init>(IFZ)V"}) N(HM,d,[](VM&,Args&)->Val{ return Val(); });
  N(HM,"<init>(Ljava/util/Map;)V",[M](VM&,Args&a)->Val{ if(auto s=M(a.o(1))) M(a.o(0))->v=s->v; return Val(); });
  N(HM,"put(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;",[M](VM&vm,Args&a)->Val{ auto m=M(a.o(0)); for(auto&e:m->v) if(vm.eq(e.first,a.o(1))){ Obj* o=e.second; e.second=a.o(2); return R(o); } m->v.push_back({a.o(1),a.o(2)}); return Val(); });
  auto mGet=[M](VM&vm,Args&a)->Val{ for(auto&e:M(a.o(0))->v) if(vm.eq(e.first,a.o(1))) return R(e.second); return a.size()>2?a.v[2]:Val(); };
  N(HM,"get(Ljava/lang/Object;)Ljava/lang/Object;",mGet); N(HM,"getOrDefault(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;",mGet);
  N(HM,"containsKey(Ljava/lang/Object;)Z",[M](VM&vm,Args&a)->Val{ for(auto&e:M(a.o(0))->v) if(vm.eq(e.first,a.o(1))) return Z(true); return Z(false); });
  N(HM,"containsValue(Ljava/lang/Object;)Z",[M](VM&vm,Args&a)->Val{ for(auto&e:M(a.o(0))->v) if(vm.eq(e.second,a.o(1))) return Z(true); return Z(false); });
  N(HM,"remove(Ljava/lang/Object;)Ljava/lang/Object;",[M](VM&vm,Args&a)->Val{ auto m=M(a.o(0)); for(size_t i=0;i<m->v.size();i++) if(vm.eq(m->v[i].first,a.o(1))){ Obj* o=m->v[i].second; m->v.erase(m->v.begin()+i); return R(o); } return Val(); });
  N(HM,"size()I",[M](VM&,Args&a)->Val{ return I((s32)M(a.o(0))->v.size()); }); N(HM,"isEmpty()Z",[M](VM&,Args&a)->Val{ return Z(M(a.o(0))->v.empty()); }); N(HM,"clear()V",[M](VM&,Args&a)->Val{ M(a.o(0))->v.clear(); return Val(); });
  N(HM,"putAll(Ljava/util/Map;)V",[M](VM&vm,Args&a)->Val{ auto m=M(a.o(0)); if(auto s=M(a.o(1))) for(auto&e:s->v){ bool f=false; for(auto&x:m->v) if(vm.eq(x.first,e.first)){ x.second=e.second; f=true; } if(!f) m->v.push_back(e); } return Val(); });
  N(HM,"keySet()Ljava/util/Set;",[M](VM&vm,Args&a)->Val{ ListO* l=(ListO*)vm.newObj("Ljava/util/HashSet;"); for(auto&e:M(a.o(0))->v) l->v.push_back(e.first); return R(l); });
  N(HM,"values()Ljava/util/Collection;",[M](VM&vm,Args&a)->Val{ ListO* l=(ListO*)vm.newObj("Ljava/util/ArrayList;"); for(auto&e:M(a.o(0))->v) l->v.push_back(e.second); return R(l); });
  N(HM,"entrySet()Ljava/util/Set;",[M](VM&vm,Args&a)->Val{ ListO* l=(ListO*)vm.newObj("Ljava/util/HashSet;"); for(auto&e:M(a.o(0))->v){ Entry* en=new Entry; en->k=vm.find("Ljava/util/Map$Entry;"); en->key=e.first; en->val=e.second; l->v.push_back(en); } return R(l); });
  N("Ljava/util/Map$Entry;","getKey()Ljava/lang/Object;",[](VM&,Args&a)->Val{ return R(((Entry*)a.o(0))->key); });
  N("Ljava/util/Map$Entry;","getValue()Ljava/lang/Object;",[](VM&,Args&a)->Val{ return R(((Entry*)a.o(0))->val); });
  N("Ljava/util/Arrays;","asList([Ljava/lang/Object;)Ljava/util/List;",[](VM&vm,Args&a)->Val{ ListO* l=(ListO*)vm.newObj("Ljava/util/ArrayList;"); for(auto&v:((Arr*)a.o(0))->v) l->v.push_back(v.r); return R(l); });
  for(auto d:{"fill([II)V","fill([FF)V","fill([ZZ)V","fill([JJ)V","fill([Ljava/lang/Object;Ljava/lang/Object;)V"}) N("Ljava/util/Arrays;",d,[](VM&,Args&a)->Val{ for(auto&v:((Arr*)a.o(0))->v) v=a.v[1]; return Val(); });
  for(auto d:{"copyOf([II)[I","copyOf([Ljava/lang/Object;I)[Ljava/lang/Object;","copyOf([FI)[F","copyOf([BI)[B"}) N("Ljava/util/Arrays;",d,[](VM&vm,Args&a)->Val{ Arr* s=(Arr*)a.o(0); Arr* x=vm.arr(s->type,a.i(1)); for(size_t i=0;i<x->v.size()&&i<s->v.size();i++) x->v[i]=s->v[i]; return R(x); });
  N("Ljava/util/Arrays;","toString([I)Ljava/lang/String;",[](VM&vm,Args&a)->Val{ std::string s="["; auto x=(Arr*)a.o(0); for(size_t i=0;i<x->v.size();i++){ if(i) s+=", "; s+=std::to_string(asI(x->v[i])); } return R(vm.str(s+"]")); });
  N("Ljava/util/Collections;","sort(Ljava/util/List;)V",[](VM&vm,Args&a)->Val{ auto l=dynamic_cast<ListO*>(a.o(0)); if(l) std::stable_sort(l->v.begin(),l->v.end(),[&](Obj*x,Obj*y){ return vm.toStr(x)<vm.toStr(y); }); return Val(); });
  N("Ljava/util/Random;","<init>()V",[](VM&,Args&)->Val{ return Val(); });
  N("Ljava/util/Random;","nextInt(I)I",[](VM&,Args&a)->Val{ static std::mt19937 g(99); return I(a.i(1)>0?(s32)(g()%(u32)a.i(1)):0); });
  N("Ljava/util/Locale;","getDefault()Ljava/util/Locale;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Ljava/util/Locale;")); });
  ST("Ljava/util/Locale;","US",[&vm]{ return R(vm.newObj("Ljava/util/Locale;")); }); ST("Ljava/util/Locale;","ENGLISH",[&vm]{ return R(vm.newObj("Ljava/util/Locale;")); }); ST("Ljava/util/Locale;","CHINA",[&vm]{ return R(vm.newObj("Ljava/util/Locale;")); });
  N("Ljava/util/Timer;","<init>()V",[](VM&,Args&)->Val{ return Val(); }); N("Ljava/util/Timer;","cancel()V",[](VM&,Args&)->Val{ return Val(); });
  N("Ljava/util/Timer;","schedule(Ljava/util/TimerTask;J)V",[](VM&,Args&a)->Val{ post(a.o(1),(double)a.l(2)); return Val(); });
  N("Ljava/util/TimerTask;","<init>()V",[](VM&,Args&)->Val{ return Val(); }); N("Ljava/util/TimerTask;","cancel()Z",[](VM&,Args&)->Val{ return Z(true); });
  ST("Ljava/nio/charset/StandardCharsets;","UTF_8",[&vm]{ return R(vm.newObj("Ljava/nio/charset/Charset;")); });
  N("Ljava/nio/charset/Charset;","forName(Ljava/lang/String;)Ljava/nio/charset/Charset;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Ljava/nio/charset/Charset;")); });

  // ================= memory: RandomAccessFile("/proc/self/mem") and ByteBuffer =================
  const std::string RAF="Ljava/io/RandomAccessFile;"; auto mm=[](Obj*o){ return (Mem*)o; };
  auto rafOpen=[](VM&vm,Args&a)->Val{ std::u16string p=dynamic_cast<Str*>(a.o(1))?vm.toStr(a.o(1)):u"/proc/self/mem"; if(p!=u"/proc/self/mem") vm.raise("Ljava/io/FileNotFoundException;",U8(p)); return Val(); };
  N(RAF,"<init>(Ljava/lang/String;Ljava/lang/String;)V",rafOpen); N(RAF,"<init>(Ljava/io/File;Ljava/lang/String;)V",[](VM&,Args&)->Val{ return Val(); });
  N(RAF,"seek(J)V",[mm](VM&,Args&a)->Val{ mm(a.o(0))->pos=(u64)a.l(1); return Val(); });
  N(RAF,"getFilePointer()J",[mm](VM&,Args&a)->Val{ return J((s64)mm(a.o(0))->pos); });
  N(RAF,"close()V",[](VM&,Args&)->Val{ return Val(); });
  auto memRead=[](VM&vm,u64 at,void* out,size_t n){ if(!dhost.memOk||!dhost.memOk(at,n,false)){ vm.warn("menu read outside the game's memory"); memset(out,0,n); return; } memcpy(out,(void*)at,n); };
  auto memWrite=[](VM&vm,u64 at,const void* in,size_t n){ if(!dhost.memOk||!dhost.memOk(at,n,true)){ vm.warn("menu write outside the game's memory"); return; } memcpy((void*)at,in,n); };
  N(RAF,"write(I)V",[mm,memWrite](VM&vm,Args&a)->Val{ u8 b=(u8)a.i(1); memWrite(vm,mm(a.o(0))->pos,&b,1); mm(a.o(0))->pos++; return Val(); });
  N(RAF,"write([B)V",[mm,memWrite](VM&vm,Args&a)->Val{ Arr* x=(Arr*)a.o(1); std::vector<u8> b; for(auto&v:x->v) b.push_back((u8)asI(v)); memWrite(vm,mm(a.o(0))->pos,b.data(),b.size()); mm(a.o(0))->pos+=b.size(); return Val(); });
  N(RAF,"write([BII)V",[mm,memWrite](VM&vm,Args&a)->Val{ Arr* x=(Arr*)a.o(1); std::vector<u8> b; for(s32 i=a.i(2);i<a.i(2)+a.i(3)&&i<(s32)x->v.size();i++) b.push_back((u8)asI(x->v[i])); memWrite(vm,mm(a.o(0))->pos,b.data(),b.size()); mm(a.o(0))->pos+=b.size(); return Val(); });
  N(RAF,"read()I",[mm,memRead](VM&vm,Args&a)->Val{ u8 b; memRead(vm,mm(a.o(0))->pos,&b,1); mm(a.o(0))->pos++; return I(b); });
  N(RAF,"readByte()B",[mm,memRead](VM&vm,Args&a)->Val{ s8 b; memRead(vm,mm(a.o(0))->pos,&b,1); mm(a.o(0))->pos++; return I(b); });
  N(RAF,"readUnsignedByte()I",[mm,memRead](VM&vm,Args&a)->Val{ u8 b; memRead(vm,mm(a.o(0))->pos,&b,1); mm(a.o(0))->pos++; return I(b); });
  N(RAF,"readBoolean()Z",[mm,memRead](VM&vm,Args&a)->Val{ u8 b; memRead(vm,mm(a.o(0))->pos,&b,1); mm(a.o(0))->pos++; return Z(b!=0); });
  auto rd=[mm,memRead](VM&vm,Args&a)->Val{ Arr* x=(Arr*)a.o(1); s32 off=a.size()>2?a.i(2):0, n=a.size()>3?a.i(3):(s32)x->v.size(); std::vector<u8> b(n); memRead(vm,mm(a.o(0))->pos,b.data(),n); for(s32 i=0;i<n;i++) x->v[off+i]=I((s8)b[i]); mm(a.o(0))->pos+=n; return I(n); };
  N(RAF,"read([B)I",rd); N(RAF,"read([BII)I",rd); N(RAF,"readFully([B)V",rd); N(RAF,"readFully([BII)V",rd);
  N(RAF,"skipBytes(I)I",[mm](VM&,Args&a)->Val{ mm(a.o(0))->pos+=a.i(1); return a.v[1]; });
  N(RAF,"length()J",[](VM&,Args&)->Val{ return J(INT64_MAX); });
  // big-endian helpers RandomAccessFile has (writeInt etc.)
  auto beW=[mm,memWrite](VM&vm,Obj*o,u64 v,int n){ u8 b[8]; for(int i=0;i<n;i++) b[i]=(u8)(v>>(8*(n-1-i))); memWrite(vm,mm(o)->pos,b,n); mm(o)->pos+=n; };
  N(RAF,"writeInt(I)V",[beW](VM&vm,Args&a)->Val{ beW(vm,a.o(0),(u32)a.i(1),4); return Val(); }); N(RAF,"writeFloat(F)V",[beW](VM&vm,Args&a)->Val{ beW(vm,a.o(0),(u32)a.i(1),4); return Val(); });
  N(RAF,"writeLong(J)V",[beW](VM&vm,Args&a)->Val{ beW(vm,a.o(0),(u64)a.l(1),8); return Val(); }); N(RAF,"writeShort(I)V",[beW](VM&vm,Args&a)->Val{ beW(vm,a.o(0),(u16)a.i(1),2); return Val(); }); N(RAF,"writeByte(I)V",[beW](VM&vm,Args&a)->Val{ beW(vm,a.o(0),(u8)a.i(1),1); return Val(); });
  auto beR=[mm,memRead](VM&vm,Obj*o,int n)->u64{ u8 b[8]; memRead(vm,mm(o)->pos,b,n); mm(o)->pos+=n; u64 v=0; for(int i=0;i<n;i++) v=(v<<8)|b[i]; return v; };
  N(RAF,"readInt()I",[beR](VM&vm,Args&a)->Val{ return I((s32)beR(vm,a.o(0),4)); }); N(RAF,"readLong()J",[beR](VM&vm,Args&a)->Val{ return J((s64)beR(vm,a.o(0),8)); }); N(RAF,"readFloat()F",[beR](VM&vm,Args&a)->Val{ return I((s32)beR(vm,a.o(0),4)); }); N(RAF,"readShort()S",[beR](VM&vm,Args&a)->Val{ return I((s16)beR(vm,a.o(0),2)); });
  const std::string BB="Ljava/nio/ByteBuffer;"; auto bb=[](Obj*o){ return (Buf*)o; };
  N(BB,"allocate(I)Ljava/nio/ByteBuffer;",[](VM&vm,Args&a)->Val{ Buf* b=(Buf*)vm.newObj("Ljava/nio/ByteBuffer;"); b->d.resize(std::max(0,a.i(0))); return R(b); });
  N(BB,"wrap([B)Ljava/nio/ByteBuffer;",[](VM&vm,Args&a)->Val{ Buf* b=(Buf*)vm.newObj("Ljava/nio/ByteBuffer;"); Arr* x=(Arr*)a.o(0); for(auto&v:x->v) b->d.push_back((u8)asI(v)); b->backing=x; return R(b); });
  ST("Ljava/nio/ByteOrder;","LITTLE_ENDIAN",[&vm]{ Obj* o=vm.newObj("Ljava/nio/ByteOrder;"); o->extra=new std::map<std::string,Val>; (*o->extra)["le"]=I(1); return R(o); });
  ST("Ljava/nio/ByteOrder;","BIG_ENDIAN",[&vm]{ Obj* o=vm.newObj("Ljava/nio/ByteOrder;"); o->extra=new std::map<std::string,Val>; (*o->extra)["le"]=I(0); return R(o); });
  N("Ljava/nio/ByteOrder;","nativeOrder()Ljava/nio/ByteOrder;",[](VM&vm,Args&)->Val{ return vm.sfield("Ljava/nio/ByteOrder;","LITTLE_ENDIAN"); });
  N(BB,"order(Ljava/nio/ByteOrder;)Ljava/nio/ByteBuffer;",[bb](VM&,Args&a)->Val{ bb(a.o(0))->le=a.o(1)&&a.o(1)->extra&&asI((*a.o(1)->extra)["le"]); return R(a.o(0)); });
  auto put=[bb](Obj*o,s32 at,u64 v,int n){ Buf* b=bb(o); size_t p=at<0?b->pos:(size_t)at; if(p+n>b->d.size()) b->d.resize(p+n); for(int i=0;i<n;i++) b->d[p+i]=(u8)(b->le?(v>>(8*i)):(v>>(8*(n-1-i)))); if(at<0) b->pos+=n; if(b->backing) for(int i=0;i<n&&p+i<b->backing->v.size();i++) b->backing->v[p+i]=I((s8)b->d[p+i]); };
  auto get=[bb](Obj*o,s32 at,int n)->u64{ Buf* b=bb(o); size_t p=at<0?b->pos:(size_t)at; u64 v=0; for(int i=0;i<n;i++){ u8 x=p+i<b->d.size()?b->d[p+i]:0; if(b->le) v|=u64(x)<<(8*i); else v=(v<<8)|x; } if(at<0) b->pos+=n; return v; };
  N(BB,"putInt(I)Ljava/nio/ByteBuffer;",[put](VM&,Args&a)->Val{ put(a.o(0),-1,(u32)a.i(1),4); return R(a.o(0)); }); N(BB,"putFloat(F)Ljava/nio/ByteBuffer;",[put](VM&,Args&a)->Val{ put(a.o(0),-1,(u32)a.i(1),4); return R(a.o(0)); });
  N(BB,"putLong(J)Ljava/nio/ByteBuffer;",[put](VM&,Args&a)->Val{ put(a.o(0),-1,(u64)a.l(1),8); return R(a.o(0)); }); N(BB,"putDouble(D)Ljava/nio/ByteBuffer;",[put](VM&,Args&a)->Val{ put(a.o(0),-1,(u64)a.l(1),8); return R(a.o(0)); });
  N(BB,"putShort(S)Ljava/nio/ByteBuffer;",[put](VM&,Args&a)->Val{ put(a.o(0),-1,(u16)a.i(1),2); return R(a.o(0)); }); N(BB,"put(B)Ljava/nio/ByteBuffer;",[put](VM&,Args&a)->Val{ put(a.o(0),-1,(u8)a.i(1),1); return R(a.o(0)); });
  N(BB,"getInt()I",[get](VM&,Args&a)->Val{ return I((s32)get(a.o(0),-1,4)); }); N(BB,"getFloat()F",[get](VM&,Args&a)->Val{ return I((s32)get(a.o(0),-1,4)); }); N(BB,"getLong()J",[get](VM&,Args&a)->Val{ return J((s64)get(a.o(0),-1,8)); });
  N(BB,"getDouble()D",[get](VM&,Args&a)->Val{ return J((s64)get(a.o(0),-1,8)); }); N(BB,"getShort()S",[get](VM&,Args&a)->Val{ return I((s16)get(a.o(0),-1,2)); }); N(BB,"get()B",[get](VM&,Args&a)->Val{ return I((s8)get(a.o(0),-1,1)); });
  N(BB,"getInt(I)I",[get](VM&,Args&a)->Val{ return I((s32)get(a.o(0),a.i(1),4)); }); N(BB,"getFloat(I)F",[get](VM&,Args&a)->Val{ return I((s32)get(a.o(0),a.i(1),4)); });
  N(BB,"array()[B",[bb](VM&vm,Args&a)->Val{ Buf* b=bb(a.o(0)); if(b->backing) return R(b->backing); Arr* x=vm.arr("[B",b->d.size()); for(size_t i=0;i<b->d.size();i++) x->v[i]=I((s8)b->d[i]); return R(x); });
  N(BB,"rewind()Ljava/nio/Buffer;",[bb](VM&,Args&a)->Val{ bb(a.o(0))->pos=0; return R(a.o(0)); }); N(BB,"flip()Ljava/nio/Buffer;",[bb](VM&,Args&a)->Val{ bb(a.o(0))->pos=0; return R(a.o(0)); }); N(BB,"clear()Ljava/nio/Buffer;",[bb](VM&,Args&a)->Val{ bb(a.o(0))->pos=0; return R(a.o(0)); });

  // ================= assets and streams =================
  N("Landroid/content/res/AssetManager;","open(Ljava/lang/String;)Ljava/io/InputStream;",[](VM&vm,Args&a)->Val{ Stream* s=(Stream*)vm.newObj("Ljava/io/InputStream;"); std::string n=U8(vm.toStr(a.o(1))); if(!dhost.asset||!dhost.asset("assets/"+n,s->d)) vm.raise("Ljava/io/FileNotFoundException;",n); return R(s); });
  N("Landroid/content/res/AssetManager;","list(Ljava/lang/String;)[Ljava/lang/String;",[](VM&vm,Args&)->Val{ return R(vm.arr("[Ljava/lang/String;",0)); });
  const std::string IS="Ljava/io/InputStream;";
  N(IS,"read()I",[](VM&,Args&a)->Val{ Stream* s=(Stream*)a.o(0); return I(s->pos<s->d.size()?s->d[s->pos++]:-1); });
  auto isRead=[](VM&,Args&a)->Val{ Stream* s=(Stream*)a.o(0); Arr* x=(Arr*)a.o(1); s32 off=a.size()>2?a.i(2):0,n=a.size()>3?a.i(3):(s32)x->v.size(); if(s->pos>=s->d.size()) return I(-1); s32 k=0; for(;k<n&&s->pos<s->d.size();k++) x->v[off+k]=I((s8)s->d[s->pos++]); return I(k); };
  N(IS,"read([B)I",isRead); N(IS,"read([BII)I",isRead);
  N(IS,"available()I",[](VM&,Args&a)->Val{ Stream* s=(Stream*)a.o(0); return I((s32)(s->d.size()-s->pos)); }); N(IS,"close()V",[](VM&,Args&)->Val{ return Val(); });
  for(auto d:{"<init>(Ljava/io/InputStream;)V","<init>(Ljava/io/InputStream;Ljava/lang/String;)V","<init>(Ljava/io/InputStream;Ljava/nio/charset/Charset;)V"}) N("Ljava/io/InputStreamReader;",d,[](VM&,Args&a)->Val{ ((Lines*)a.o(0))->s=(Stream*)a.o(1); return Val(); });
  for(auto d:{"<init>(Ljava/io/Reader;)V","<init>(Ljava/io/Reader;I)V"}) N("Ljava/io/BufferedReader;",d,[](VM&,Args&a)->Val{ auto r=dynamic_cast<Lines*>(a.o(1)); ((Lines*)a.o(0))->s=r?r->s:nullptr; return Val(); });
  N("Ljava/io/BufferedReader;","readLine()Ljava/lang/String;",[](VM&vm,Args&a)->Val{ Stream* s=((Lines*)a.o(0))->s; if(!s||s->pos>=s->d.size()) return Val(); std::string l; while(s->pos<s->d.size()&&s->d[s->pos]!='\n') l+=(char)s->d[s->pos++]; if(s->pos<s->d.size()) s->pos++; if(!l.empty()&&l.back()=='\r') l.pop_back(); return R(vm.str(l)); });
  N("Ljava/io/Reader;","close()V",[](VM&,Args&)->Val{ return Val(); });
  N("Ljava/io/ByteArrayOutputStream;","<init>()V",[](VM&,Args&)->Val{ return Val(); });
  vm.nmake["Ljava/io/ByteArrayOutputStream;"]=[]{ return new Stream; };
  N("Ljava/io/ByteArrayOutputStream;","write([BII)V",[](VM&,Args&a)->Val{ Stream* s=(Stream*)a.o(0); Arr* x=(Arr*)a.o(1); for(s32 i=a.i(2);i<a.i(2)+a.i(3);i++) s->d.push_back((u8)asI(x->v[i])); return Val(); });
  N("Ljava/io/ByteArrayOutputStream;","toByteArray()[B",[](VM&vm,Args&a)->Val{ Stream* s=(Stream*)a.o(0); Arr* x=vm.arr("[B",s->d.size()); for(size_t i=0;i<s->d.size();i++) x->v[i]=I((s8)s->d[i]); return R(x); });
  N("Ljava/io/ByteArrayOutputStream;","toString()Ljava/lang/String;",[](VM&vm,Args&a)->Val{ Stream* s=(Stream*)a.o(0); return R(vm.str(std::string(s->d.begin(),s->d.end()))); });
  N("Ljava/io/ByteArrayOutputStream;","close()V",[](VM&,Args&)->Val{ return Val(); }); N("Ljava/io/ByteArrayOutputStream;","flush()V",[](VM&,Args&)->Val{ return Val(); });
  // files: the menu's save manager and downloads are not part of the PC port
  for(auto d:{"<init>(Ljava/lang/String;)V","<init>(Ljava/io/File;Ljava/lang/String;)V","<init>(Ljava/lang/String;Ljava/lang/String;)V"}) N("Ljava/io/File;",d,[](VM&,Args&)->Val{ return Val(); });
  for(auto d:{"exists()Z","isFile()Z","isDirectory()Z","mkdirs()Z","mkdir()Z","createNewFile()Z","delete()Z","canRead()Z"}) N("Ljava/io/File;",d,[](VM&,Args&)->Val{ return Z(false); });
  N("Ljava/io/File;","listFiles()[Ljava/io/File;",[](VM&,Args&)->Val{ return Val(); }); N("Ljava/io/File;","length()J",[](VM&,Args&)->Val{ return J(0); });
  N("Ljava/io/File;","getName()Ljava/lang/String;",[](VM&vm,Args&)->Val{ return R(vm.str("")); }); N("Ljava/io/File;","getAbsolutePath()Ljava/lang/String;",[](VM&vm,Args&)->Val{ return R(vm.str("")); }); N("Ljava/io/File;","getPath()Ljava/lang/String;",[](VM&vm,Args&)->Val{ return R(vm.str("")); });
  for(auto c:{"Ljava/io/FileInputStream;","Ljava/io/FileOutputStream;","Ljava/io/FileReader;","Ljava/io/FileWriter;"}) for(auto d:{"<init>(Ljava/lang/String;)V","<init>(Ljava/io/File;)V","<init>(Ljava/io/File;Z)V","<init>(Ljava/lang/String;Z)V"}) N(c,d,[](VM&vm,Args&)->Val{ vm.raise("Ljava/io/FileNotFoundException;","files are not available in the PC menu"); });
  // the face page's "keep" button writes its script into this one folder of the phone's storage; no other path can be opened from the menu
  { const std::u16string SD=u"/storage/emulated/0/", KD=U16("/storage/emulated/0/NBA2K20\xE2\x9E\xA2Xue Wangjia\xE2\x81\xB7\xC2\xB9\xE2\x81\xB7/Create face pinching script function");
    auto pathOf=[](Obj* o)->std::u16string{ if(o&&o->extra&&o->extra->count("path")) return ((Str*)(*o->extra)["path"].r)->s; return u""; };
    auto setPath=[KD](VM&vm,Obj* o,const std::u16string&p){ if(p.rfind(KD,0)!=0) return; if(!o->extra) o->extra=new std::map<std::string,Val>; (*o->extra)["path"]=R(vm.str(p)); };
    auto hostOf=[SD,KD](const std::u16string&p)->std::wstring{ if(dhost.storage.empty()||p.rfind(KD,0)!=0) return L""; std::u16string n=p.size()>KD.size()?p.substr(KD.size()+1):u""; if(n.find_first_of(u"\\/:*?\"<>|")!=std::u16string::npos||n==u"."||n==u"..") return L""; std::u16string r=p.substr(SD.size()); return dhost.storage+L"/"+std::wstring(r.begin(),r.end()); };
    const std::string FC="Ljava/io/File;", FO="Ljava/io/FileOutputStream;";
    N(FC,"<init>(Ljava/lang/String;)V",[setPath](VM&vm,Args&a)->Val{ if(a.o(1)) setPath(vm,a.o(0),vm.toStr(a.o(1))); return Val(); });
    N(FC,"<init>(Ljava/io/File;Ljava/lang/String;)V",[setPath,pathOf](VM&vm,Args&a)->Val{ std::u16string p=pathOf(a.o(1)); if(!p.empty()&&a.o(2)) setPath(vm,a.o(0),p+u"/"+vm.toStr(a.o(2))); return Val(); });
    N(FC,"exists()Z",[pathOf,hostOf](VM&,Args&a)->Val{ std::wstring h=hostOf(pathOf(a.o(0))); return Z(!h.empty()&&GetFileAttributesW(h.c_str())!=INVALID_FILE_ATTRIBUTES); });
    N(FC,"mkdirs()Z",[pathOf,hostOf](VM&,Args&a)->Val{ std::wstring h=hostOf(pathOf(a.o(0))); if(h.empty()) return Z(false); for(size_t i=dhost.storage.size()+1;i<=h.size();i++) if(i==h.size()||h[i]=='/') CreateDirectoryW(h.substr(0,i).c_str(),0); return Z(GetFileAttributesW(h.c_str())!=INVALID_FILE_ATTRIBUTES); });
    N(FC,"getAbsolutePath()Ljava/lang/String;",[pathOf](VM&vm,Args&a)->Val{ return R(vm.str(pathOf(a.o(0)))); });
    N(FO,"<init>(Ljava/io/File;)V",[pathOf,hostOf](VM&vm,Args&a)->Val{ std::wstring h=hostOf(pathOf(a.o(1))); FILE* f=h.empty()?nullptr:_wfopen(h.c_str(),L"wb"); if(!f) vm.raise("Ljava/io/FileNotFoundException;","this file cannot be created"); fclose(f); if(!a.o(0)->extra) a.o(0)->extra=new std::map<std::string,Val>; (*a.o(0)->extra)["host"]=R(vm.str(std::u16string(h.begin(),h.end()))); return Val(); });
    N(FO,"write([B)V",[](VM&vm,Args&a)->Val{ Obj* o=a.o(0); if(!o->extra||!o->extra->count("host")||!a.o(1)) vm.raise("Ljava/io/IOException;","the file is not open"); auto&s=((Str*)(*o->extra)["host"].r)->s; Arr* x=(Arr*)a.o(1); std::string b; for(auto&v:x->v) b+=(char)asI(v); FILE* f=_wfopen(std::wstring(s.begin(),s.end()).c_str(),L"ab"); if(!f) vm.raise("Ljava/io/IOException;","the file could not be written"); bool ok=fwrite(b.data(),1,b.size(),f)==b.size(); ok=fclose(f)==0&&ok; if(!ok) vm.raise("Ljava/io/IOException;","the file could not be written"); return Val(); });
    N(FO,"close()V",[](VM&,Args&)->Val{ return Val(); }); N(FO,"flush()V",[](VM&,Args&)->Val{ return Val(); }); }
  N("Landroid/os/Environment;","getExternalStorageDirectory()Ljava/io/File;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Ljava/io/File;")); });
  N("Landroid/util/Log;","d(Ljava/lang/String;Ljava/lang/String;)I",[](VM&,Args&)->Val{ return I(0); }); N("Landroid/util/Log;","e(Ljava/lang/String;Ljava/lang/String;)I",[](VM&,Args&)->Val{ return I(0); });
  N("Landroid/util/Log;","e(Ljava/lang/String;Ljava/lang/String;Ljava/lang/Throwable;)I",[](VM&vm,Args&a)->Val{ vm.log("menu: "+U8(vm.toStr(a.o(1)))+" "+vm.describe(a.o(2))); return I(0); });
  N("Landroid/util/Log;","i(Ljava/lang/String;Ljava/lang/String;)I",[](VM&,Args&)->Val{ return I(0); }); N("Landroid/util/Log;","w(Ljava/lang/String;Ljava/lang/String;)I",[](VM&,Args&)->Val{ return I(0); });
  N("Landroid/text/TextUtils;","isEmpty(Ljava/lang/CharSequence;)Z",[](VM&vm,Args&a)->Val{ return Z(!a.o(0)||vm.toStr(a.o(0)).empty()); });
  N("Landroid/text/TextUtils;","equals(Ljava/lang/CharSequence;Ljava/lang/CharSequence;)Z",[](VM&vm,Args&a)->Val{ if(a.o(0)==a.o(1)) return Z(true); if(!a.o(0)||!a.o(1)) return Z(false); return Z(vm.toStr(a.o(0))==vm.toStr(a.o(1))); });
  N("Landroid/text/TextUtils;","join(Ljava/lang/CharSequence;Ljava/lang/Iterable;)Ljava/lang/String;",[](VM&vm,Args&a)->Val{ std::u16string o,sep=vm.toStr(a.o(0)); auto l=dynamic_cast<ListO*>(a.o(1)); if(l) for(size_t i=0;i<l->v.size();i++){ if(i) o+=sep; o+=vm.toStr(l->v[i]); } return R(vm.str(o)); });
  ST("Landroid/text/TextUtils$TruncateAt;","END",[&vm]{ return R(vm.newObj("Landroid/text/TextUtils$TruncateAt;")); }); ST("Landroid/text/TextUtils$TruncateAt;","MARQUEE",[&vm]{ return R(vm.newObj("Landroid/text/TextUtils$TruncateAt;")); });
  ST("Landroid/os/Build$VERSION;","SDK_INT",[]{ return I(30); }); ST("Landroid/os/Build;","MODEL",[&vm]{ return R(vm.str("PC")); }); ST("Landroid/os/Build;","BRAND",[&vm]{ return R(vm.str("PC")); }); ST("Landroid/os/Build;","MANUFACTURER",[&vm]{ return R(vm.str("PC")); }); ST("Landroid/os/Build$VERSION;","RELEASE",[&vm]{ return R(vm.str("11")); });
  for(auto n:{"DEVICE","BOARD","HARDWARE","PRODUCT","CPU_ABI","RADIO","DISPLAY","ID"}) ST("Landroid/os/Build;",n,[&vm]{ return R(vm.str("PC")); });
  ST("Landroid/os/Build;","SUPPORTED_ABIS",[&vm]{ Arr* x=vm.arr("[Ljava/lang/String;",1); x->v[0]=R(vm.str("x86_64 (ARM64 translated)")); return R(x); });
  N("Landroid/os/Build;","getRadioVersion()Ljava/lang/String;",[](VM&vm,Args&)->Val{ return R(vm.str("none")); });
  const std::string NF="Ljava/text/NumberFormat;";
  N(NF,"getInstance()Ljava/text/NumberFormat;",[](VM&vm,Args&)->Val{ Obj* o=vm.newObj("Ljava/text/NumberFormat;"); o->extra=new std::map<std::string,Val>; (*o->extra)["max"]=I(3); (*o->extra)["min"]=I(0); return R(o); });
  N(NF,"setMaximumFractionDigits(I)V",[](VM&,Args&a)->Val{ (*a.o(0)->extra)["max"]=a.v[1]; return Val(); }); N(NF,"setMinimumFractionDigits(I)V",[](VM&,Args&a)->Val{ (*a.o(0)->extra)["min"]=a.v[1]; return Val(); });
  N(NF,"setGroupingUsed(Z)V",[](VM&,Args&)->Val{ return Val(); });
  auto nfmt=[](VM&vm,Obj*o,double v)->Val{ int mx=asI((*o->extra)["max"]), mn=asI((*o->extra)["min"]); char b[64]; snprintf(b,64,"%.*f",mx,v); std::string s=b; if(s.find('.')!=std::string::npos){ while(!s.empty()&&s.back()=='0'&&(int)(s.size()-s.find('.')-1)>mn) s.pop_back(); if(s.back()=='.') s.pop_back(); } return R(vm.str(s)); };
  N(NF,"format(D)Ljava/lang/String;",[nfmt](VM&vm,Args&a)->Val{ return nfmt(vm,a.o(0),a.d(1)); }); N(NF,"format(J)Ljava/lang/String;",[nfmt](VM&vm,Args&a)->Val{ return nfmt(vm,a.o(0),(double)a.l(1)); });
  (void)NUL;
}
}
#pragma pop_macro("D")
#pragma pop_macro("N")
