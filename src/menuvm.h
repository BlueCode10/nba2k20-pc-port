#pragma once
#pragma push_macro("N")
#pragma push_macro("D")
#undef N
#undef D
// Runs the modded APK's own menu code (MainWindow.intView) with the PC parts in droid.h / droidview.h.
#include "droidview.h"

namespace menuvm {
using namespace droid;
struct Bases{ u64 lib=0, fmod=0, malloc3211608=0; };
inline VM* vm=nullptr; inline View* root=nullptr; inline std::string error;
inline std::function<Bases()> bases;
inline std::function<void(u64,int,const std::string&)> freeze;   // address, type (0 int,1 float,2 double,3 word,4 byte,5 qword), value
inline std::function<void(u64)> unfreeze;
inline std::function<void(VM&)> extraInstall;

inline int typeOf(VM&v,Obj* t){ if(!t||!t->extra) return 0; std::u16string n=v.toStr((*t->extra)["name"].r); static const char16_t* names[]={u"INT",u"FLOAT",u"DOUBLE",u"WORD",u"BYTE",u"QWORD",u"STRING"}; for(int i=0;i<7;i++) if(n==names[i]) return i; return 0; }
inline int typeSize(int t){ return t==2||t==5?8:t==3?2:t==4?1:4; }
inline bool readMem(u64 a,void* o,size_t n){ if(!dhost.memOk||!dhost.memOk(a,n,false)){ memset(o,0,n); return false; } memcpy(o,(void*)a,n); return true; }
inline void writeValue(u64 a,int t,const std::string& s){ if(!dhost.memOk||!dhost.memOk(a,typeSize(t),true)){ printf("[menu] address not writable\n"); return; } if(getenv("MENU_SHOT")){ u64 L=bases?bases().lib:0; printf("[menu] write \"%s\" type %d at lib+%lld\n",s.c_str(),t,(long long)(a-L)); } char* e; switch(t){ case 1:{ float f=strtof(s.c_str(),&e); if(e!=s.c_str()) *(float*)a=f; break; } case 2:{ double d=strtod(s.c_str(),&e); if(e!=s.c_str()) *(double*)a=d; break; } case 3: *(s16*)a=(s16)strtol(s.c_str(),&e,10); break; case 4: *(s8*)a=(s8)strtol(s.c_str(),&e,10); break; case 5: *(s64*)a=strtoll(s.c_str(),&e,10); break; default:{ long long x=strtoll(s.c_str(),&e,10); if(e!=s.c_str()) *(s32*)a=(s32)x; } } }

inline Klass* findByName(VM& v,const std::string& cls){ return v.find(cls); }
inline void setStatic(VM& v,const std::string& cls,const std::string& name,Val val){ Klass* k=v.find(cls); v.initClass(k); k->statics[name]=val; }
inline void refreshBases(){ if(!vm||!bases) return; Bases b=bases(); const std::string S="Lpers/shengsheng/windowmod/set;"; Klass* k=vm->find(S); vm->initClass(k); auto&st=k->statics;
  st["lib_nba2k20_clean_opt"]=J((s64)b.lib); st["lib_nba2k20_clean_opt_cd"]=J((s64)(b.lib+38584320)); st["lib_nba2k20_clean_opt_bss"]=J((s64)(b.lib+46415872));
  st["lib_fmod"]=J((s64)b.fmod); st["lib_fmod_cd"]=J((s64)(b.fmod+1134592)); st["lib_fmod_bss"]=J((s64)(b.fmod+1208320));
  st["libc_malloc_3211608"]=J((s64)b.malloc3211608); st["libc_malloc_FF4_3211608"]=J((s64)(b.malloc3211608?b.malloc3211608-4084:0)); st["libc_malloc"]=J((s64)(b.malloc3211608?b.malloc3211608-4084:0)); /* the mod takes the start of the block here, not the marker inside it */ st["libc_malloc_15993"]=J(0); }

inline void overrides(VM& v){
  auto O=[&](const std::string&k,Native fn){ v.overrides[k]=fn; };
  const std::string AE="Lpers/shengsheng/addrtools/AddrToolsE;->", AT="Lpers/shengsheng/addrtools/AddrTools;->";
  auto lib=[](VM&,Args&)->Val{ return J(bases?(s64)bases().lib:0); };
  O(AE+"getLibAddr(Ljava/lang/String;)J",[](VM&v,Args&a)->Val{ std::u16string n=v.toStr(a.o(0)); Bases b=bases?bases():Bases(); return J((s64)(n.find(u"fmod")!=std::u16string::npos?b.fmod:b.lib)); }); (void)lib;
  O(AE+"writeAddr(Ljava/lang/String;JLpers/shengsheng/addrtools/AddrTools$dataTypes;)V",[](VM&v,Args&a)->Val{ writeValue((u64)a.l(1),typeOf(v,a.o(2)),U8(v.toStr(a.o(0)))); return Val(); });
  // player names (the APK keeps these two in its own library): a UTF-16 text, and a pointer to it that may move to the game's free name space, marked with "**"
  O(AT+"readUTF16(J)Ljava/lang/String;",[](VM&v,Args&a)->Val{ u64 p=(u64)a.l(0); if(!p) return Val(); std::u16string s; for(int i=0;i<256;i++){ u16 c; if(!readMem(p+i*2,&c,2)||!c) break; s+=(char16_t)c; } return R(v.str(s)); });
  O("Lpers/shengsheng/windowmod/menu/PlayerWear;->editPlayerName(J[B)V",[](VM&,Args&a)->Val{ u64 at=(u64)a.l(0),p=0; Arr* x=(Arr*)a.o(1); if(!at||!x||!readMem(at,&p,8)||!p) return Val(); std::string b; for(auto&v:x->v) b+=(char)asI(v); size_t n=b.size();
    u64 e=p; u16 c=1; for(int i=0;i<4096;i++){ if(!readMem(e,&c,2)) return Val(); e+=2; if(!c) break; } if(c) return Val();
    if(p+n<=e){ if(dhost.memOk(p,n,true)) memcpy((void*)p,b.data(),n); else printf("[menu] the player's name is in read-only memory\n"); return Val(); }
    for(u64 page=0,end=e+(64ull<<20);e<end;e+=2){ if((e>>12)!=page){ if(!dhost.memOk(e-2,4096+n+8,true)) break; page=e>>12; } const u16* q=(const u16*)e; if(q[0]==0x2a&&q[-1]==0&&q[1]==0x2a){ memcpy((void*)e,b.data(),n); if(dhost.memOk(at,8,true)) *(u64*)at=e; *(u32*)(e+n)=0x002a002a; if(getenv("MENU_SHOT")) printf("[menu] name moved to free space\n"); return Val(); } }
    printf("[menu] no free space for a longer player name\n"); return Val(); });
  O(AE+"writeAllAddr(Ljava/lang/String;JLpers/shengsheng/addrtools/AddrTools$dataTypes;)V",[](VM&v,Args&a)->Val{ writeValue((u64)a.l(1),typeOf(v,a.o(2)),U8(v.toStr(a.o(0)))); return Val(); });
  O(AE+"freezeAddr(JLpers/shengsheng/addrtools/AddrTools$dataTypes;Ljava/lang/String;)V",[](VM&v,Args&a)->Val{ if(freeze) freeze((u64)a.l(0),typeOf(v,a.o(1)),U8(v.toStr(a.o(2)))); return Val(); });
  O(AE+"unfreezeAddr(J)V",[](VM&,Args&a)->Val{ if(unfreeze) unfreeze((u64)a.l(0)); return Val(); });
  O(AE+"getDword(J)I",[](VM&,Args&a)->Val{ s32 x; readMem((u64)a.l(0),&x,4); return I(x); }); O(AE+"readInt(J)I",[](VM&,Args&a)->Val{ s32 x; readMem((u64)a.l(0),&x,4); return I(x); });
  O(AE+"getFloat(J)F",[](VM&,Args&a)->Val{ s32 x; readMem((u64)a.l(0),&x,4); return I(x); }); O(AE+"readFloat(J)F",[](VM&,Args&a)->Val{ s32 x; readMem((u64)a.l(0),&x,4); return I(x); });
  O(AE+"getQword(J)J",[](VM&,Args&a)->Val{ s64 x; readMem((u64)a.l(0),&x,8); return J(x); }); O(AE+"readLong(J)J",[](VM&,Args&a)->Val{ s64 x; readMem((u64)a.l(0),&x,8); return J(x); });
  O(AE+"getDouble(J)D",[](VM&,Args&a)->Val{ s64 x; readMem((u64)a.l(0),&x,8); return J(x); });
  O(AE+"getByte(J)B",[](VM&,Args&a)->Val{ s8 x; readMem((u64)a.l(0),&x,1); return I(x); }); O(AE+"getWord(J)S",[](VM&,Args&a)->Val{ s16 x; readMem((u64)a.l(0),&x,2); return I(x); });
  O(AE+"getAddrPtr64(J)J",[](VM&,Args&a)->Val{ s64 x; readMem((u64)a.l(0),&x,8); return J(x); }); O(AE+"getAddrPtr32(J)J",[](VM&,Args&a)->Val{ u32 x; readMem((u64)a.l(0),&x,4); return J(x); });
  O(AE+"getAddrPtr(JLpers/shengsheng/addrtools/AddrTools$pointerBit;)J",[](VM&,Args&a)->Val{ s64 x; readMem((u64)a.l(0),&x,8); return J(x); });
  O(AE+"getAddrValueToChar(JLpers/shengsheng/addrtools/AddrTools$dataTypes;)Ljava/lang/String;",[](VM&v,Args&a)->Val{ int t=typeOf(v,a.o(1)); u64 x=0; readMem((u64)a.l(0),&x,typeSize(t)); std::string s; if(t==1){ float f; memcpy(&f,&x,4); s=jnum(f,true); } else if(t==2){ double d; memcpy(&d,&x,8); s=jnum(d,false); } else if(t==5) s=std::to_string((s64)x); else if(t==3) s=std::to_string((s16)x); else if(t==4) s=std::to_string((s8)x); else s=std::to_string((s32)x); return R(v.str(s)); });
  for(auto d:{"setrwMem(J)V","setrwPid(I)V","iintMapsAddr(Lpers/shengsheng/addrtools/AddrTools$mapsTypes;)V","SearchValue(Ljava/lang/String;Lpers/shengsheng/addrtools/AddrTools$dataTypes;)V","filtAddr(Ljava/lang/String;JLpers/shengsheng/addrtools/AddrTools$dataTypes;)V"}) O(AE+d,[](VM&,Args&)->Val{ return Val(); });
  O(AE+"getSpecAddr(I)J",[](VM&,Args&)->Val{ return J(0); });
  O(AT+"<clinit>()V",[](VM&,Args&)->Val{ return Val(); });               // would load the phone-only native library
  O(AT+"getPid(Ljava/lang/String;)I",[](VM&,Args&)->Val{ return I(1); }); O(AT+"getMem(I)I",[](VM&,Args&)->Val{ return I(0); });
  // FreezeThread keeps values written; the PC menu does that every 100 ms in its frame loop
  const std::string FT="Lpers/shengsheng/windowmod/menu/addressjson/FreezeThread;->";
  O(FT+"freezeAddr(Ljava/lang/String;JLpers/shengsheng/addrtools/AddrTools$dataTypes;)V",[](VM&v,Args&a)->Val{ if(freeze) freeze((u64)a.l(2),typeOf(v,a.o(3)),U8(v.toStr(a.o(1)))); return Val(); });
  O(FT+"unfreezeAddr(JLjava/lang/String;)V",[](VM&v,Args&a)->Val{ if(a.o(2)) writeValue((u64)a.l(1),0,U8(v.toStr(a.o(2)))); if(unfreeze) unfreeze((u64)a.l(1)); return Val(); });
  O(FT+"unfreezeAddr(Ljava/lang/String;JLpers/shengsheng/addrtools/AddrTools$dataTypes;)V",[](VM&v,Args&a)->Val{ if(unfreeze) unfreeze((u64)a.l(2)); writeValue((u64)a.l(2),typeOf(v,a.o(3)),U8(v.toStr(a.o(1)))); return Val(); });
  // the menu's own pop-up message
  O("Lpers/shengsheng/windowmod/toolsclass/Library;->提示Toast(Ljava/lang/String;Ljava/lang/String;)V",[](VM&v,Args&a)->Val{ if(dhost.toast) dhost.toast(a.o(0)?v.toStr(a.o(0)):u"",a.o(1)?v.toStr(a.o(1)):u""); return Val(); });
  O("Lpers/shengsheng/windowmod/toolsclass/Library;->提示Toast(Landroid/content/Context;Ljava/lang/String;)V",[](VM&v,Args&a)->Val{ if(dhost.toast) dhost.toast(u"",a.o(1)?v.toStr(a.o(1)):u""); return Val(); });
  O("Lpers/shengsheng/windowmod/toolsclass/Library;->RunShell(Ljava/lang/String;)V",[](VM&,Args&)->Val{ return Val(); });
  O("Lpers/shengsheng/windowmod/MainWindow$MyDialogFragment;->onStop()V",[](VM&,Args&)->Val{ if(dhost.closeMenu) dhost.closeMenu(); return Val(); });
  O("Lpers/shengsheng/windowmod/MemorySDK;->getBase(ILjava/lang/String;Ljava/lang/String;I)J",[](VM&v,Args&a)->Val{ std::u16string n=v.toStr(a.o(1)); Bases b=bases?bases():Bases(); return J((s64)(n.find(u"fmod")!=std::u16string::npos?b.fmod:b.lib)); });
}

// load every classes*.dex of the APK (repacked APKs number or merge them differently) and build the menu; returns false (with error set) if anything fails
inline bool noMenu=false; // the APK was read, but the menu is not in it
inline bool start(const std::function<bool(const std::string&,std::vector<u8>&)>& apk){
  error.clear(); delete vm; vm=new VM; VM& v=*vm; dhost.asset=apk;
  noMenu=false; std::string have; for(int i=1;i<=20;i++){ std::string n=i==1?"classes.dex":"classes"+std::to_string(i)+".dex"; std::vector<u8> d; if(!apk(n,d)) continue; size_t sz=d.size(); bool ok=v.addDex(std::move(d)); have+=" "+n+"("+std::to_string(sz)+(ok?")":", not readable)"); }
  printf("[menu] code files in the APK:%s\n",have.empty()?" none that can be read":have.c_str()); if(v.files.empty()){ error="no code file in the APK can be read"; return false; }
  for(size_t i=0;i<v.files.size();i++) if(v.files[i]->classIndex.count("Lpers/shengsheng/windowmod/MainWindow;")){ std::rotate(v.files.begin(),v.files.begin()+i,v.files.begin()+i+1); break; } // the menu's own file is searched first
  if(!v.files[0]->classIndex.count("Lpers/shengsheng/windowmod/MainWindow;")){ error="this APK has no 12 SB menu code"; noMenu=true; return false; }
  install(v); installViews(v); if(extraInstall) extraInstall(v); overrides(v); v.budget=400000000;
  try{
    theContext=v.newObj("Landroid/app/Activity;");
    setStatic(v,"Lpers/shengsheng/windowmod/toolsclass/SPUtil;","context",R(theContext));
    setStatic(v,"Lpres/shengsheng/sngui/SNGui;","CuclGuiContext",R(theContext));
    setStatic(v,"Lpers/shengsheng/windowmod/StarterActivity;","theThis",R(theContext));
    setStatic(v,"Lpers/shengsheng/windowmod/MyApplication;","mHandler",R(v.newObj("Landroid/os/Handler;")));
    setStatic(v,"Lpers/shengsheng/windowmod/MyApplication;","context",R(theContext));
    { Klass* k=v.find("Lpers/shengsheng/windowmod/MyApplication;"); v.initClass(k); for(auto&s:k->statics) if(s.first!="mHandler"&&s.first!="context"&&s.first!="thisApplication"&&!s.second.r) s.second=R(v.str("En")); }
    Obj* win=v.newObj("Landroid/view/Window;"); setStatic(v,"Lpers/shengsheng/windowmod/MainWindow$MyDialogFragment;","window",R(win)); /* the menu window itself: the close button calls its onStop */ setStatic(v,"Lpers/shengsheng/windowmod/MainWindow;","MyDialogFragment",R(v.newObj("Lpers/shengsheng/windowmod/MainWindow$MyDialogFragment;")));
    refreshBases();
    setStatic(v,"Lpers/shengsheng/windowmod/set;","mem",R(v.construct("Lpers/shengsheng/windowmod/MemorySDK$IO;","(Ljava/lang/String;Ljava/lang/String;)V",{R(v.str("/proc/self/mem")),R(v.str("rw"))})));
    // fonts as StarterActivity sets them
    Klass* gs=v.find("Lpers/shengsheng/windowmod/GMSettings;"); v.initClass(gs);
    std::u16string fontName=u"PixelFont.ttf"; for(auto&s:gs->statics) if(dynamic_cast<Str*>(s.second.r)&&v.toStr(s.second.r).find(u".ttf")!=std::u16string::npos) fontName=v.toStr(s.second.r);
    Obj* am=v.callVirtual(theContext,"getAssets","()Landroid/content/res/AssetManager;",{}).r;
    auto tf=[&](const std::u16string&n){ return v.callStatic("Landroid/graphics/Typeface;","createFromAsset","(Landroid/content/res/AssetManager;Ljava/lang/String;)Landroid/graphics/Typeface;",{R(am),R(v.str(n))}); };
    setStatic(v,"Lpers/shengsheng/windowmod/myreslib/MyFont;","global",tf(u"font/"+fontName)); setStatic(v,"Lpers/shengsheng/windowmod/myreslib/MyFont;","bold",tf(u"font/MainFont.ttf")); setStatic(v,"Lpers/shengsheng/windowmod/myreslib/MyFont;","main",tf(u"font/MainFont.ttf"));
    for(auto n:{"pixel","lcd","droidSansMono"}) setStatic(v,"Lpers/shengsheng/windowmod/myreslib/MyFont;",n,tf(std::u16string(u"font/")+(std::string(n)=="pixel"?u"PixelFont.ttf":std::string(n)=="lcd"?u"LCDFont.ttf":u"DroidSansMono.ttf")));
    setStatic(v,"Lpres/shengsheng/sngui/SNGui;","Fonts",v.sfield("Lpers/shengsheng/windowmod/myreslib/MyFont;","global")); setStatic(v,"Lpres/shengsheng/sngui/SNGui;","FontsSize",F(13));
    v.budget=200000000;
    try{ v.callStatic("Lpres/shengsheng/sngui/SNGui;","setFontTypefaceALL","(Landroid/graphics/Typeface;)V",{v.sfield("Lpers/shengsheng/windowmod/myreslib/MyFont;","global")}); } catch(JThrow&e){ v.log("font set-up: "+v.describe(e.ex)); }
    try{ v.callStatic("Lpres/shengsheng/sngui/SNGui;","setFontSizeALL","(F)V",{F(13)}); } catch(JThrow&e){ v.log("font size set-up: "+v.describe(e.ex)); }
    v.budget=400000000;
    Val r=v.callStatic("Lpers/shengsheng/windowmod/MainWindow;","intView","(Landroid/content/Context;)Landroid/view/View;",{R(theContext)});
    printf("[menu] steps used: %lld\n",400000000-v.budget); root=V(r.r); if(!root){ error="menu code returned no view"; return false; }
  } catch(JThrow& e){ error="menu code stopped: "+v.describe(e.ex); return false; }
  catch(std::exception& e){ error=std::string("menu engine error: ")+e.what(); return false; }
  return true; }

// call a view's listener the way Android does after a tap; errors are logged, not fatal
inline void guard(const std::function<void()>& fn){ if(!vm) return; vm->budget=50000000; refreshBases(); try{ fn(); } catch(JThrow& e){ vm->log("menu action stopped: "+vm->describe(e.ex)); } catch(std::exception& e){ vm->log(std::string("menu engine error: ")+e.what()); } }
// test builds only (MENU_CLICKS "A"): presses every button on the page that is open, with 77 in the empty boxes, and writes down what fails
inline void pressAll(){ if(!root) return; std::vector<View*> edits,btns; std::function<void(View*,float)> walk=[&](View* v,float x){ if(!v||v->vis!=0) return; x+=v->x; if(x>root->w*0.96f) return; if(x>root->w*0.33f){ if(v->kind==K_EDIT) edits.push_back(v); else if(v->click) btns.push_back(v); } if(v->kind==K_FLIPPER){ if(v->shown>=0&&v->shown<(int)v->kids.size()) walk(v->kids[v->shown],x); return; } for(auto k:v->kids) walk(k,x); }; walk(root,0);
  for(auto e:edits) if(e->text.empty()) e->text=u"77"; printf("[menu] pressing %zu buttons, %zu boxes\n",btns.size(),edits.size());
  std::function<std::string(View*)> label=[&](View* v)->std::string{ std::string s=U8(v->text); for(auto k:v->kids) s+=" "+label(k); return s; };
  for(auto b:btns){ View* row=b->parent?b->parent:b; printf("[menu] press [%s] in [%s]\n",U8(b->text).c_str(),label(row).substr(0,90).c_str()); guard([&]{ vm->callVirtual(b->click,"onClick","(Landroid/view/View;)V",{R(b)}); });
    for(size_t i=dialogs.size();i-->0;) if(dialogs[i]->showing){ Dialog* d=dialogs[i]; printf("[menu]  dialog: %zu choices, ok button %s\n",d->items.size(),U8(d->posText).c_str()); if(d->itemsL&&!d->items.empty()) guard([&]{ vm->callVirtual(d->itemsL,"onClick","(Landroid/content/DialogInterface;I)V",{R(d),I(0)}); }); d->showing=false; dialogs.erase(dialogs.begin()+i); } } }
// the title typing effect the Android menu starts when its window finishes opening (MyDialogFragment reveal end)
inline void startTitle(){ if(!vm) return; VM& v=*vm; guard([&]{ Val t=v.sfield("Lpers/shengsheng/windowmod/MainWindow;","顶部布局T"); View* tv=V(t.r); if(!tv||!tv->text.empty()) return;
  std::u16string s=u"MOD MENU EDITION BY RYOJIN2K"; Shader* sh=(Shader*)v.newObj("Landroid/graphics/LinearGradient;"); float w=dhost.textWidth?dhost.textWidth(tv->face?tv->face->font:nullptr,s,tv->textSize):tv->textSize*s.size()*0.6f;
  sh->x0=0; sh->y0=0; sh->x1=w; sh->y1=0; for(s32 c:{-6274305,-6274305,-6274305,-37889,-57714,-57714,-11730945,-10747987}) sh->colors.push_back((u32)c); sh->tile=2; tv->shader=sh; tv->shR=40; tv->shC=0xFFFFFFFF;
  Obj* tw=v.construct("Lpers/shengsheng/windowmod/toolsclass/TextTypeWriter;","(Landroid/widget/TextView;)V",{R(tv)}); v.callVirtual(tw,"设置动画文字","(Ljava/lang/CharSequence;)V",{R(v.str(s))}); }); }
}
#pragma pop_macro("D")
#pragma pop_macro("N")
