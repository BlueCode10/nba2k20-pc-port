#pragma once
#pragma push_macro("N")
#pragma push_macro("D")
#undef N
#undef D
// Android views, drawables, dialogs, toasts, handlers and preferences for the menu code.
#include "droid.h"

namespace droid {
inline std::function<void(View*,s32,s32)> measureHook;          // set by the layout engine
inline std::map<std::string,Prefs*> prefsCache;
inline u32 parseColor(VM&vm,const std::u16string&s){ std::string c=U8(s); if(!c.empty()&&c[0]=='#'){ std::string h=c.substr(1); u32 v=(u32)strtoul(h.c_str(),0,16); if(h.size()==6) return 0xFF000000|v; if(h.size()==8) return v; if(h.size()==3){ u32 r=(v>>8)&15,g=(v>>4)&15,b=v&15; return 0xFF000000|(r*17)<<16|(g*17)<<8|(b*17); } }
  static const std::map<std::string,u32> named={{"black",0xFF000000},{"white",0xFFFFFFFF},{"red",0xFFFF0000},{"green",0xFF00FF00},{"blue",0xFF0000FF},{"yellow",0xFFFFFF00},{"cyan",0xFF00FFFF},{"magenta",0xFFFF00FF},{"gray",0xFF888888},{"grey",0xFF888888},{"transparent",0}}; std::string l=c; for(auto&ch:l) ch=(char)tolower(ch); auto it=named.find(l); if(it!=named.end()) return it->second; vm.raise("Ljava/lang/IllegalArgumentException;","Unknown color"); }
inline std::u16string viewText(VM&vm,View* v,int& n,std::u16string* first){ std::u16string all; if(!v) return all; if(v->kind==K_TEXT||v->kind==K_BUTTON||v->kind==K_EDIT){ if(n==0&&first) *first=v->text; else all+=(all.empty()?u"":u" ")+v->text; n++; } for(View* k:v->kids){ std::u16string t=viewText(vm,k,n,first); if(!t.empty()) all+=(all.empty()?u"":u" ")+t; } return all; }
inline void defaultLP(VM&vm,View* parent,View* child){ if(child->lp) return; if(parent->kind==K_LINEAR) child->lp=parent->orient==1?newLP(vm,"Landroid/widget/LinearLayout$LayoutParams;",-1,-2):newLP(vm,"Landroid/widget/LinearLayout$LayoutParams;",-2,-2); else if(parent->kind==K_SCROLL) child->lp=newLP(vm,"Landroid/widget/FrameLayout$LayoutParams;",-1,-2); else if(parent->kind==K_HSCROLL) child->lp=newLP(vm,"Landroid/widget/FrameLayout$LayoutParams;",-2,-1); else child->lp=newLP(vm,"Landroid/widget/FrameLayout$LayoutParams;",-1,-1); }
inline void addChild(VM&vm,View* parent,View* child,int index,Obj* lp){ if(!parent) vm.raise("Ljava/lang/NullPointerException;","addView"); if(!child){ vm.warn("a menu page could not be built on PC (empty view added)"); return; } if(child->parent){ vm.raise("Ljava/lang/IllegalStateException;","The specified child already has a parent."); } if(lp) child->lp=lp; defaultLP(vm,parent,child); child->parent=parent; if(index<0||index>(int)parent->kids.size()) parent->kids.push_back(child); else parent->kids.insert(parent->kids.begin()+index,child); }
inline void removeChild(View* parent,View* child){ if(!parent) return; auto it=std::find(parent->kids.begin(),parent->kids.end(),child); if(it!=parent->kids.end()){ parent->kids.erase(it); child->parent=nullptr; } }
inline void applyProp(View* v,const std::string&p,float val){ if(!v) return; if(p=="translationX"||p=="x") v->tx=val; else if(p=="translationY"||p=="y") v->ty=val; else if(p=="alpha") v->alpha=val; else if(p=="scaleX") v->sx=val; else if(p=="scaleY") v->sy=val; }
inline std::function<bool(Anim*)> timedAnim;                    // animations of the floating windows run in real time; inside the menu they jump to the end
inline void startAnim(VM&vm,Anim* a){ if(timedAnim&&timedAnim(a)) return; for(auto&p:a->props) applyProp(a->target,p.first,p.second); for(Obj* part:a->parts) if(auto x=dynamic_cast<Anim*>(part)) startAnim(vm,x);
  if(a->update){ Anim* self=a; if(!self->vals.empty()){ (void)self; } try{ vm.callVirtual(a->update,"onAnimationUpdate","(Landroid/animation/ValueAnimator;)V",{R(a)}); } catch(JThrow&e){ vm.log("animation: "+vm.describe(e.ex)); } }
  if(a->listener){ for(auto m:{"onAnimationStart","onAnimationEnd"}){ try{ Method* mm=vm.lookup(a->listener->k,std::string(m)+"(Landroid/animation/Animator;)V"); if(mm){ Args q; q.v={R(a->listener),R(a)}; vm.invoke(mm,q); } } catch(JThrow&e){ vm.log("animation: "+vm.describe(e.ex)); } } } }

inline void installViews(VM& vm){
  auto N=[&](const std::string&cls,const std::string&m,Native fn){ vm.natives[cls+"->"+m]=fn; };
  auto ST=[&](const std::string&c,const std::string&n,std::function<Val()> f){ vm.nstatics[c+"->"+n]=f; };
  auto NOP=[](VM&,Args&)->Val{ return Val(); }; auto SELF=[](VM&,Args&a)->Val{ return R(a.o(0)); };
  const float dn=dhost.density;
  // ---- context, resources, display ----
  const std::string CX="Landroid/content/Context;";
  auto metrics=[&vm,dn]{ Obj* m=vm.newObj("Landroid/util/DisplayMetrics;"); m->extra=new std::map<std::string,Val>; (*m->extra)["density"]=F(dn); (*m->extra)["scaledDensity"]=F(dn); (*m->extra)["densityDpi"]=I((s32)(dn*160)); (*m->extra)["widthPixels"]=I(dhost.screenW); (*m->extra)["heightPixels"]=I(dhost.screenH); (*m->extra)["xdpi"]=F(dn*160); (*m->extra)["ydpi"]=F(dn*160); return m; };
  static Obj* resources=nullptr; static Obj* assets=nullptr; static Obj* wm=nullptr;
  auto res=[&vm]{ if(!resources) resources=vm.newObj("Landroid/content/res/Resources;"); return resources; };
  N(CX,"getResources()Landroid/content/res/Resources;",[res](VM&,Args&)->Val{ return R(res()); });
  N(CX,"getAssets()Landroid/content/res/AssetManager;",[](VM&vm,Args&)->Val{ if(!assets) assets=vm.newObj("Landroid/content/res/AssetManager;"); return R(assets); });
  N("Landroid/content/res/Resources;","getAssets()Landroid/content/res/AssetManager;",[](VM&vm,Args&)->Val{ if(!assets) assets=vm.newObj("Landroid/content/res/AssetManager;"); return R(assets); });
  N("Landroid/content/res/Resources;","getSystem()Landroid/content/res/Resources;",[res](VM&,Args&)->Val{ return R(res()); });
  N("Landroid/content/res/Resources;","getDisplayMetrics()Landroid/util/DisplayMetrics;",[metrics](VM&,Args&)->Val{ return R(metrics()); });
  N("Landroid/content/res/Resources;","getDimensionPixelSize(I)I",[](VM&,Args&)->Val{ return I(0); });
  N("Landroid/content/res/Resources;","getIdentifier(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)I",[](VM&,Args&)->Val{ return I(0); });
  N("Landroid/content/res/Resources;","getConfiguration()Landroid/content/res/Configuration;",[](VM&vm,Args&)->Val{ Obj* c=vm.newObj("Landroid/content/res/Configuration;"); c->extra=new std::map<std::string,Val>; (*c->extra)["orientation"]=I(2); return R(c); });
  N(CX,"getApplicationContext()Landroid/content/Context;",SELF); N(CX,"getBaseContext()Landroid/content/Context;",SELF);
  N(CX,"getPackageName()Ljava/lang/String;",[](VM&vm,Args&)->Val{ return R(vm.str("com.t2ksports.nba2k20and")); });
  N(CX,"getSystemService(Ljava/lang/String;)Ljava/lang/Object;",[](VM&vm,Args&a)->Val{ std::u16string n=vm.toStr(a.o(1)); if(n==u"window"){ if(!wm) wm=vm.newObj("Landroid/view/WindowManager;"); return R(wm); } return Val(); });
  N(CX,"getSystemService(Ljava/lang/Class;)Ljava/lang/Object;",[](VM&,Args&)->Val{ return Val(); });
  N(CX,"getSharedPreferences(Ljava/lang/String;I)Landroid/content/SharedPreferences;",[](VM&vm,Args&a)->Val{ std::string n=U8(vm.toStr(a.o(1))); Prefs*& p=prefsCache[n]; if(!p){ p=(Prefs*)vm.newObj("Landroid/content/SharedPreferences;"); p->name=n; p->load(); } return R(p); });
  N("Landroid/preference/PreferenceManager;","getDefaultSharedPreferences(Landroid/content/Context;)Landroid/content/SharedPreferences;",[](VM&vm,Args&)->Val{ Prefs*& p=prefsCache["default"]; if(!p){ p=(Prefs*)vm.newObj("Landroid/content/SharedPreferences;"); p->name="default"; p->load(); } return R(p); });
  N(CX,"getMainLooper()Landroid/os/Looper;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/os/Looper;")); });
  for(auto d:{"startActivity(Landroid/content/Intent;)V","sendBroadcast(Landroid/content/Intent;)V"}) N(CX,d,NOP);
  N(CX,"getPackageManager()Landroid/content/pm/PackageManager;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/content/pm/PackageManager;")); });
  N(CX,"getString(I)Ljava/lang/String;",[](VM&vm,Args&)->Val{ return R(vm.str("")); });
  N(CX,"getFilesDir()Ljava/io/File;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Ljava/io/File;")); }); N(CX,"getExternalFilesDir(Ljava/lang/String;)Ljava/io/File;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Ljava/io/File;")); });
  N(CX,"getTheme()Landroid/content/res/Resources$Theme;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/content/res/Resources$Theme;")); });
  N("Landroid/view/WindowManager;","getDefaultDisplay()Landroid/view/Display;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/view/Display;")); });
  for(auto d:{"addView(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V","removeView(Landroid/view/View;)V","removeViewImmediate(Landroid/view/View;)V","updateViewLayout(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V"}) N("Landroid/view/WindowManager;",d,NOP);
  N("Landroid/view/Display;","getWidth()I",[](VM&,Args&)->Val{ return I(dhost.screenW); }); N("Landroid/view/Display;","getHeight()I",[](VM&,Args&)->Val{ return I(dhost.screenH); });
  N("Landroid/view/Display;","getRefreshRate()F",[](VM&,Args&)->Val{ return F(60); }); N("Landroid/view/Display;","getRotation()I",[](VM&,Args&)->Val{ return I(1); });
  for(auto d:{"getMetrics(Landroid/util/DisplayMetrics;)V","getRealMetrics(Landroid/util/DisplayMetrics;)V"}) N("Landroid/view/Display;",d,[metrics](VM&,Args&a)->Val{ Obj* m=metrics(); Obj* t=a.o(1); if(t){ if(!t->extra) t->extra=new std::map<std::string,Val>; *t->extra=*m->extra; } return Val(); });
  N("Landroid/util/DisplayMetrics;","<init>()V",[metrics](VM&,Args&a)->Val{ Obj* m=metrics(); a.o(0)->extra=new std::map<std::string,Val>(*m->extra); return Val(); });
  N("Landroid/util/TypedValue;","applyDimension(IFLandroid/util/DisplayMetrics;)F",[dn](VM&,Args&a)->Val{ s32 u=a.i(0); float v=a.f(1); return F(u==0?v:u==1||u==2?v*dn:u==3?v*dn*160/72:v); });
  N("Landroid/content/pm/PackageManager;","getPackageInfo(Ljava/lang/String;I)Landroid/content/pm/PackageInfo;",[](VM&vm,Args&)->Val{ Obj* p=vm.newObj("Landroid/content/pm/PackageInfo;"); p->extra=new std::map<std::string,Val>; (*p->extra)["versionName"]=R(vm.str("1.0")); (*p->extra)["versionCode"]=I(1); return R(p); });
  N("Landroid/content/Intent;","<init>()V",NOP); N("Landroid/content/Intent;","<init>(Ljava/lang/String;)V",NOP); N("Landroid/content/Intent;","<init>(Ljava/lang/String;Landroid/net/Uri;)V",NOP); N("Landroid/content/Intent;","<init>(Landroid/content/Context;Ljava/lang/Class;)V",NOP);
  for(auto d:{"addFlags(I)Landroid/content/Intent;","setFlags(I)Landroid/content/Intent;","addCategory(Ljava/lang/String;)Landroid/content/Intent;","setClassName(Landroid/content/Context;Ljava/lang/String;)Landroid/content/Intent;","setData(Landroid/net/Uri;)Landroid/content/Intent;","putExtra(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;"}) N("Landroid/content/Intent;",d,SELF);
  N("Landroid/net/Uri;","parse(Ljava/lang/String;)Landroid/net/Uri;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/net/Uri;")); });
  N("Landroid/provider/Settings;","canDrawOverlays(Landroid/content/Context;)Z",[](VM&,Args&)->Val{ return Z(true); });
  // ---- typeface, colour, drawables, shaders ----
  auto face=[&vm](const std::string&asset,int style)->Typeface*{ Typeface* t=(Typeface*)vm.newObj("Landroid/graphics/Typeface;"); t->font=dhost.typeface?dhost.typeface(asset):nullptr; t->style=style; return t; };
  N("Landroid/graphics/Typeface;","createFromAsset(Landroid/content/res/AssetManager;Ljava/lang/String;)Landroid/graphics/Typeface;",[face](VM&vm,Args&a)->Val{ return R(face("assets/"+U8(vm.toStr(a.o(1))),0)); });
  N("Landroid/graphics/Typeface;","create(Landroid/graphics/Typeface;I)Landroid/graphics/Typeface;",[](VM&vm,Args&a)->Val{ Typeface* t=(Typeface*)vm.newObj("Landroid/graphics/Typeface;"); if(auto s=dynamic_cast<Typeface*>(a.o(0))) t->font=s->font; t->style=a.i(1); return R(t); });
  N("Landroid/graphics/Typeface;","create(Ljava/lang/String;I)Landroid/graphics/Typeface;",[face](VM&,Args&a)->Val{ return R(face("",a.i(1))); });
  N("Landroid/graphics/Typeface;","defaultFromStyle(I)Landroid/graphics/Typeface;",[face](VM&,Args&a)->Val{ return R(face("",a.i(0))); });
  for(auto n:{"DEFAULT","SANS_SERIF","SERIF"}) ST("Landroid/graphics/Typeface;",n,[face]{ return R(face("",0)); });
  ST("Landroid/graphics/Typeface;","DEFAULT_BOLD",[face]{ return R(face("",1)); }); ST("Landroid/graphics/Typeface;","MONOSPACE",[face]{ return R(face("mono",0)); });
  N("Landroid/graphics/Typeface;","getStyle()I",[](VM&,Args&a)->Val{ return I(((Typeface*)a.o(0))->style); });
  N("Landroid/graphics/Color;","parseColor(Ljava/lang/String;)I",[](VM&vm,Args&a)->Val{ return I((s32)parseColor(vm,vm.toStr(a.o(0)))); });
  N("Landroid/graphics/Color;","argb(IIII)I",[](VM&,Args&a)->Val{ return I((s32)(((u32)a.i(0)&255)<<24|((u32)a.i(1)&255)<<16|((u32)a.i(2)&255)<<8|((u32)a.i(3)&255))); });
  N("Landroid/graphics/Color;","rgb(III)I",[](VM&,Args&a)->Val{ return I((s32)(0xFF000000u|((u32)a.i(0)&255)<<16|((u32)a.i(1)&255)<<8|((u32)a.i(2)&255))); });
  N("Landroid/graphics/Color;","alpha(I)I",[](VM&,Args&a)->Val{ return I(((u32)a.i(0))>>24); }); N("Landroid/graphics/Color;","red(I)I",[](VM&,Args&a)->Val{ return I((a.i(0)>>16)&255); }); N("Landroid/graphics/Color;","green(I)I",[](VM&,Args&a)->Val{ return I((a.i(0)>>8)&255); }); N("Landroid/graphics/Color;","blue(I)I",[](VM&,Args&a)->Val{ return I(a.i(0)&255); });
  N("Landroid/graphics/Color;","HSVToColor([F)I",[](VM&,Args&a)->Val{ Arr* x=(Arr*)a.o(0); float h=asF(x->v[0]),s=asF(x->v[1]),v=asF(x->v[2]); float c=v*s, hp=fmodf(h/60.f,6), q=c*(1-fabsf(fmodf(hp,2)-1)); float r=0,g=0,b=0; if(hp<1){r=c;g=q;} else if(hp<2){r=q;g=c;} else if(hp<3){g=c;b=q;} else if(hp<4){g=q;b=c;} else if(hp<5){r=q;b=c;} else {r=c;b=q;} float m=v-c; auto B=[](float f){ return (u32)std::min(255.f,std::max(0.f,(f)*255+0.5f)); }; return I((s32)(0xFF000000u|B(r+m)<<16|B(g+m)<<8|B(b+m))); });
  const char* orients[]={"TOP_BOTTOM","TR_BL","RIGHT_LEFT","BR_TL","BOTTOM_TOP","BL_TR","LEFT_RIGHT","TL_BR"};
  for(int i=0;i<8;i++) ST("Landroid/graphics/drawable/GradientDrawable$Orientation;",orients[i],[&vm,i]{ Obj* o=vm.newObj("Landroid/graphics/drawable/GradientDrawable$Orientation;"); o->extra=new std::map<std::string,Val>; (*o->extra)["o"]=I(i); return R(o); });
  const std::string GD="Landroid/graphics/drawable/GradientDrawable;"; auto Dr=[](Obj*o){ return (Drawable*)o; };
  N(GD,"<init>()V",NOP);
  N(GD,"<init>(Landroid/graphics/drawable/GradientDrawable$Orientation;[I)V",[Dr](VM&,Args&a)->Val{ Drawable* d=Dr(a.o(0)); d->orient=a.o(1)&&a.o(1)->extra?asI((*a.o(1)->extra)["o"]):0; if(auto x=dynamic_cast<Arr*>(a.o(2))) for(auto&v:x->v) d->colors.push_back((u32)asI(v)); return Val(); });
  N(GD,"setColor(I)V",[Dr](VM&,Args&a)->Val{ Dr(a.o(0))->color=(u32)a.i(1); Dr(a.o(0))->hasColor=true; Dr(a.o(0))->colors.clear(); return Val(); });
  N(GD,"setColors([I)V",[Dr](VM&,Args&a)->Val{ Drawable* d=Dr(a.o(0)); d->colors.clear(); d->hasColor=false; if(auto x=dynamic_cast<Arr*>(a.o(1))) for(auto&v:x->v) d->colors.push_back((u32)asI(v)); return Val(); });
  N(GD,"setOrientation(Landroid/graphics/drawable/GradientDrawable$Orientation;)V",[Dr](VM&,Args&a)->Val{ Dr(a.o(0))->orient=a.o(1)&&a.o(1)->extra?asI((*a.o(1)->extra)["o"]):0; return Val(); });
  N(GD,"setCornerRadius(F)V",[Dr](VM&,Args&a)->Val{ Dr(a.o(0))->radius=a.f(1); Dr(a.o(0))->radii.clear(); return Val(); });
  N(GD,"setCornerRadii([F)V",[Dr](VM&,Args&a)->Val{ Drawable* d=Dr(a.o(0)); d->radii.clear(); if(auto x=dynamic_cast<Arr*>(a.o(1))) for(auto&v:x->v) d->radii.push_back(asF(v)); return Val(); });
  N(GD,"setStroke(II)V",[Dr](VM&,Args&a)->Val{ Dr(a.o(0))->strokeW=(float)a.i(1); Dr(a.o(0))->strokeC=(u32)a.i(2); return Val(); });
  N(GD,"setStroke(IIFF)V",[Dr](VM&,Args&a)->Val{ Dr(a.o(0))->strokeW=(float)a.i(1); Dr(a.o(0))->strokeC=(u32)a.i(2); return Val(); });
  N(GD,"setShape(I)V",[Dr](VM&,Args&a)->Val{ Dr(a.o(0))->shape=a.i(1); return Val(); });
  for(auto d:{"setGradientType(I)V","setGradientRadius(F)V","setGradientCenter(FF)V","setDither(Z)V","setUseLevel(Z)V","setSize(II)V"}) N(GD,d,NOP);
  N("Landroid/graphics/drawable/Drawable;","setAlpha(I)V",NOP); N("Landroid/graphics/drawable/Drawable;","mutate()Landroid/graphics/drawable/Drawable;",SELF);
  N("Landroid/graphics/drawable/Drawable;","setBounds(IIII)V",[](VM&,Args&a)->Val{ Drawable* d=(Drawable*)a.o(0); d->bl=(float)a.i(1); d->bt=(float)a.i(2); d->br=(float)a.i(3); d->bb=(float)a.i(4); return Val(); }); N("Landroid/graphics/drawable/Drawable;","setColorFilter(ILandroid/graphics/PorterDuff$Mode;)V",NOP);
  N("Landroid/graphics/drawable/Drawable;","getIntrinsicWidth()I",[](VM&,Args&a)->Val{ return I(((Drawable*)a.o(0))->bw?((Drawable*)a.o(0))->bw:-1); }); N("Landroid/graphics/drawable/Drawable;","getIntrinsicHeight()I",[](VM&,Args&a)->Val{ return I(((Drawable*)a.o(0))->bh?((Drawable*)a.o(0))->bh:-1); });
  N("Landroid/graphics/drawable/ColorDrawable;","<init>(I)V",[Dr](VM&,Args&a)->Val{ Dr(a.o(0))->type=1; Dr(a.o(0))->color=(u32)a.i(1); Dr(a.o(0))->hasColor=true; return Val(); });
  N("Landroid/graphics/drawable/ColorDrawable;","<init>()V",[Dr](VM&,Args&a)->Val{ Dr(a.o(0))->type=1; return Val(); });
  N("Landroid/graphics/drawable/ColorDrawable;","setColor(I)V",[Dr](VM&,Args&a)->Val{ Dr(a.o(0))->color=(u32)a.i(1); Dr(a.o(0))->hasColor=true; return Val(); });
  N("Landroid/graphics/drawable/LayerDrawable;","<init>([Landroid/graphics/drawable/Drawable;)V",[Dr](VM&,Args&a)->Val{ Drawable* d=Dr(a.o(0)); d->type=2; if(auto x=dynamic_cast<Arr*>(a.o(1))) for(auto&v:x->v) if(auto l=dynamic_cast<Drawable*>(v.r)) d->layers.push_back(l); return Val(); });
  auto lpar=[](Obj*o,s32 i)->std::array<float,7>&{ Drawable* d=(Drawable*)o; if((s32)d->lparams.size()<=i) d->lparams.resize(i+1,std::array<float,7>{-1,-1,-1,0,0,0,0}); return d->lparams[i]; };
  N("Landroid/graphics/drawable/LayerDrawable;","setLayerInset(IIIII)V",[lpar](VM&,Args&a)->Val{ auto&p=lpar(a.o(0),a.i(1)); for(int k=0;k<4;k++) p[3+k]=(float)a.i(2+k); return Val(); });
  N("Landroid/graphics/drawable/LayerDrawable;","setLayerGravity(II)V",[lpar](VM&,Args&a)->Val{ lpar(a.o(0),a.i(1))[2]=(float)a.i(2); return Val(); });
  N("Landroid/graphics/drawable/LayerDrawable;","setLayerWidth(II)V",[lpar](VM&,Args&a)->Val{ lpar(a.o(0),a.i(1))[0]=(float)a.i(2); return Val(); });
  N("Landroid/graphics/drawable/LayerDrawable;","setLayerHeight(II)V",[lpar](VM&,Args&a)->Val{ lpar(a.o(0),a.i(1))[1]=(float)a.i(2); return Val(); });
  N("Landroid/graphics/drawable/LayerDrawable;","setLayerSize(III)V",[lpar](VM&,Args&a)->Val{ auto&p=lpar(a.o(0),a.i(1)); p[0]=(float)a.i(2); p[1]=(float)a.i(3); return Val(); });
  N("Landroid/graphics/drawable/LayerDrawable;","getDrawable(I)Landroid/graphics/drawable/Drawable;",[](VM&,Args&a)->Val{ Drawable* d=(Drawable*)a.o(0); return R(a.i(1)>=0&&a.i(1)<(s32)d->layers.size()?d->layers[a.i(1)]:nullptr); });
  N("Landroid/graphics/drawable/LayerDrawable;","getNumberOfLayers()I",[](VM&,Args&a)->Val{ return I((s32)((Drawable*)a.o(0))->layers.size()); });
  N("Landroid/graphics/drawable/Drawable;","<init>()V",NOP);
  N("Landroid/graphics/drawable/Drawable;","getBounds()Landroid/graphics/Rect;",[](VM&vm,Args&a)->Val{ Drawable* d=(Drawable*)a.o(0); Obj* r=vm.newObj("Landroid/graphics/Rect;"); r->extra=new std::map<std::string,Val>; (*r->extra)["left"]=I((s32)d->bl); (*r->extra)["top"]=I((s32)d->bt); (*r->extra)["right"]=I((s32)d->br); (*r->extra)["bottom"]=I((s32)d->bb); return R(r); });
  N("Landroid/graphics/drawable/Drawable;","invalidateSelf()V",NOP); N("Landroid/graphics/drawable/Drawable;","getOpacity()I",[](VM&,Args&)->Val{ return I(-3); });
  N("Landroid/graphics/drawable/Drawable;","setColorFilter(Landroid/graphics/ColorFilter;)V",NOP);
  N("Landroid/graphics/drawable/BitmapDrawable;","<init>(Landroid/content/res/Resources;Landroid/graphics/Bitmap;)V",[Dr](VM&,Args&a)->Val{ Drawable* d=Dr(a.o(0)); d->type=3; if(auto b=dynamic_cast<Bitmap*>(a.o(2))){ d->bmp=b->img; d->bw=b->w; d->bh=b->h; } return Val(); });
  N("Landroid/graphics/drawable/BitmapDrawable;","getBitmap()Landroid/graphics/Bitmap;",[](VM&vm,Args&a)->Val{ Drawable* d=(Drawable*)a.o(0); Bitmap* b=(Bitmap*)vm.newObj("Landroid/graphics/Bitmap;"); b->img=d->bmp; b->w=d->bw; b->h=d->bh; return R(b); });
  N("Landroid/graphics/drawable/StateListDrawable;","<init>()V",NOP); N("Landroid/graphics/drawable/StateListDrawable;","addState([ILandroid/graphics/drawable/Drawable;)V",[Dr](VM&,Args&a)->Val{ Drawable* d=Dr(a.o(0)); Arr* st=(Arr*)a.o(1); if(auto l=dynamic_cast<Drawable*>(a.o(2))) if(d->layers.empty()||(st&&st->v.empty())){ d->type=2; d->layers={l}; } return Val(); });
  N("Landroid/graphics/LinearGradient;","<init>(FFFF[I[FLandroid/graphics/Shader$TileMode;)V",[](VM&,Args&a)->Val{ Shader* s=(Shader*)a.o(0); s->x0=a.f(1); s->y0=a.f(2); s->x1=a.f(3); s->y1=a.f(4); if(auto x=dynamic_cast<Arr*>(a.o(5))) for(auto&v:x->v) s->colors.push_back((u32)asI(v)); if(auto x=dynamic_cast<Arr*>(a.o(6))) for(auto&v:x->v) s->pos.push_back(asF(v)); s->tile=a.o(7)&&a.o(7)->extra?asI((*a.o(7)->extra)["t"]):0; return Val(); });
  N("Landroid/graphics/LinearGradient;","<init>(FFFFIILandroid/graphics/Shader$TileMode;)V",[](VM&,Args&a)->Val{ Shader* s=(Shader*)a.o(0); s->x0=a.f(1); s->y0=a.f(2); s->x1=a.f(3); s->y1=a.f(4); s->colors={(u32)a.i(5),(u32)a.i(6)}; s->tile=a.o(7)&&a.o(7)->extra?asI((*a.o(7)->extra)["t"]):0; return Val(); });
  int tm=0; for(auto n:{"CLAMP","REPEAT","MIRROR"}){ int t=tm++; ST("Landroid/graphics/Shader$TileMode;",n,[&vm,t]{ Obj* o=vm.newObj("Landroid/graphics/Shader$TileMode;"); o->extra=new std::map<std::string,Val>; (*o->extra)["t"]=I(t); return R(o); }); }
  N("Landroid/graphics/Shader;","setLocalMatrix(Landroid/graphics/Matrix;)V",[](VM&,Args&a)->Val{ (void)a; return Val(); });
  N("Landroid/graphics/Matrix;","<init>()V",NOP); N("Landroid/graphics/Matrix;","setTranslate(FF)V",NOP);
  // paint (only what TextView.getPaint() users need)
  N("Landroid/graphics/Paint;","<init>()V",NOP); N("Landroid/text/TextPaint;","<init>()V",NOP);
  N("Landroid/graphics/Paint;","setShader(Landroid/graphics/Shader;)Landroid/graphics/Shader;",[](VM&,Args&a)->Val{ Obj* p=a.o(0); if(p->extra&&p->extra->count("view")) if(auto v=V((*p->extra)["view"].r)) v->shader=dynamic_cast<Shader*>(a.o(1)); return R(a.o(1)); });
  N("Landroid/graphics/Paint;","measureText(Ljava/lang/String;)F",[](VM&vm,Args&a)->Val{ Obj* p=a.o(0); View* v=p->extra&&p->extra->count("view")?V((*p->extra)["view"].r):nullptr; float sz=v?v->textSize:14*dhost.density; void* f=v&&v->face?v->face->font:nullptr; return F(dhost.textWidth?dhost.textWidth(f,vm.toStr(a.o(1)),sz):sz*vm.toStr(a.o(1)).size()*0.6f); });
  N("Landroid/graphics/Paint;","getTextSize()F",[](VM&,Args&a)->Val{ Obj* p=a.o(0); View* v=p->extra&&p->extra->count("view")?V((*p->extra)["view"].r):nullptr; return F(v?v->textSize:14*dhost.density); });
  for(auto d:{"setAntiAlias(Z)V","setColor(I)V","setStrokeWidth(F)V","setStyle(Landroid/graphics/Paint$Style;)V","setTextSize(F)V","setFakeBoldText(Z)V","setUnderlineText(Z)V","setTextAlign(Landroid/graphics/Paint$Align;)V","setAlpha(I)V","setFlags(I)V","setDither(Z)V","setStrokeCap(Landroid/graphics/Paint$Cap;)V"}) N("Landroid/graphics/Paint;",d,NOP);
  N("Landroid/graphics/Paint;","setTypeface(Landroid/graphics/Typeface;)Landroid/graphics/Typeface;",[](VM&,Args&a)->Val{ return R(a.o(1)); });
  // ---- bitmaps ----
  auto decode=[](VM&vm,const std::vector<u8>&b)->Val{ if(!dhost.image) return Val(); int w=0,h=0; void* img=dhost.image(b,w,h); if(!img) return Val(); Bitmap* bm=(Bitmap*)vm.newObj("Landroid/graphics/Bitmap;"); bm->img=img; bm->w=w; bm->h=h; return R(bm); };
  N("Landroid/graphics/BitmapFactory;","decodeStream(Ljava/io/InputStream;)Landroid/graphics/Bitmap;",[decode](VM&vm,Args&a)->Val{ Stream* s=dynamic_cast<Stream*>(a.o(0)); if(!s) return Val(); return decode(vm,s->d); });
  N("Landroid/graphics/BitmapFactory;","decodeByteArray([BII)Landroid/graphics/Bitmap;",[decode](VM&vm,Args&a)->Val{ Arr* x=(Arr*)a.o(0); std::vector<u8> b; for(s32 i=a.i(1);i<a.i(1)+a.i(2)&&i<(s32)x->v.size();i++) b.push_back((u8)asI(x->v[i])); return decode(vm,b); });
  N("Landroid/graphics/BitmapFactory;","decodeResource(Landroid/content/res/Resources;I)Landroid/graphics/Bitmap;",NOP);
  N("Landroid/graphics/Bitmap;","getWidth()I",[](VM&,Args&a)->Val{ return I(((Bitmap*)a.o(0))->w); }); N("Landroid/graphics/Bitmap;","getHeight()I",[](VM&,Args&a)->Val{ return I(((Bitmap*)a.o(0))->h); });
  N("Landroid/graphics/Bitmap;","isRecycled()Z",[](VM&,Args&)->Val{ return Z(false); }); N("Landroid/graphics/Bitmap;","recycle()V",NOP);
  N("Landroid/graphics/Bitmap;","createScaledBitmap(Landroid/graphics/Bitmap;IIZ)Landroid/graphics/Bitmap;",[](VM&vm,Args&a)->Val{ Bitmap* s=(Bitmap*)a.o(0); if(!s) return Val(); Bitmap* b=(Bitmap*)vm.newObj("Landroid/graphics/Bitmap;"); b->img=s->img; b->w=a.i(1); b->h=a.i(2); return R(b); });
  // ---- layout params ----
  for(auto c:{"Landroid/view/ViewGroup$LayoutParams;","Landroid/view/ViewGroup$MarginLayoutParams;","Landroid/widget/LinearLayout$LayoutParams;","Landroid/widget/FrameLayout$LayoutParams;","Landroid/widget/RelativeLayout$LayoutParams;","Landroid/widget/AbsListView$LayoutParams;","Landroid/view/WindowManager$LayoutParams;"}){
    N(c,"<init>(II)V",[](VM&vm,Args&a)->Val{ lpf(vm,a.o(0),"width")=a.v[1]; lpf(vm,a.o(0),"height")=a.v[2]; lpf(vm,a.o(0),"gravity")=I(-1); return Val(); });
    N(c,"<init>()V",[](VM&vm,Args&a)->Val{ lpf(vm,a.o(0),"width")=I(-1); lpf(vm,a.o(0),"height")=I(-1); lpf(vm,a.o(0),"gravity")=I(-1); return Val(); });
    N(c,"<init>(IIF)V",[](VM&vm,Args&a)->Val{ lpf(vm,a.o(0),"width")=a.v[1]; lpf(vm,a.o(0),"height")=a.v[2]; lpf(vm,a.o(0),"weight")=a.v[3]; lpf(vm,a.o(0),"gravity")=I(-1); return Val(); });
    N(c,"<init>(III)V",[](VM&vm,Args&a)->Val{ lpf(vm,a.o(0),"width")=a.v[1]; lpf(vm,a.o(0),"height")=a.v[2]; lpf(vm,a.o(0),"gravity")=a.v[3]; return Val(); });
    N(c,"<init>(Landroid/view/ViewGroup$LayoutParams;)V",[](VM&vm,Args&a)->Val{ if(a.o(1)&&a.o(1)->extra) a.o(0)->extra=new std::map<std::string,Val>(*a.o(1)->extra); else { lpf(vm,a.o(0),"width")=I(-2); lpf(vm,a.o(0),"height")=I(-2); } return Val(); });
    N(c,"<init>(Landroid/view/ViewGroup$MarginLayoutParams;)V",[](VM&vm,Args&a)->Val{ if(a.o(1)&&a.o(1)->extra) a.o(0)->extra=new std::map<std::string,Val>(*a.o(1)->extra); else { lpf(vm,a.o(0),"width")=I(-2); lpf(vm,a.o(0),"height")=I(-2); } return Val(); });
    N(c,"setMargins(IIII)V",[](VM&vm,Args&a)->Val{ lpf(vm,a.o(0),"leftMargin")=a.v[1]; lpf(vm,a.o(0),"topMargin")=a.v[2]; lpf(vm,a.o(0),"rightMargin")=a.v[3]; lpf(vm,a.o(0),"bottomMargin")=a.v[4]; return Val(); });
    N(c,"addRule(I)V",NOP); N(c,"addRule(II)V",NOP); }
  // ---- views ----
  const std::string VW="Landroid/view/View;";
  N(VW,"setLayoutParams(Landroid/view/ViewGroup$LayoutParams;)V",[](VM&,Args&a)->Val{ V(a.o(0))->lp=a.o(1); return Val(); });
  N(VW,"getLayoutParams()Landroid/view/ViewGroup$LayoutParams;",[](VM&vm,Args&a)->Val{ View* v=V(a.o(0)); if(!v->lp) v->lp=newLP(vm,"Landroid/widget/LinearLayout$LayoutParams;",-2,-2); return R(v->lp); });
  N(VW,"setPadding(IIII)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); for(int i=0;i<4;i++) v->pad[i]=(float)a.i(1+i); return Val(); });
  N(VW,"setPaddingRelative(IIII)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); for(int i=0;i<4;i++) v->pad[i]=(float)a.i(1+i); return Val(); });
  N(VW,"getPaddingLeft()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->pad[0]); }); N(VW,"getPaddingTop()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->pad[1]); }); N(VW,"getPaddingRight()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->pad[2]); }); N(VW,"getPaddingBottom()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->pad[3]); });
  auto setBg=[](VM&,Args&a)->Val{ View* v=V(a.o(0)); v->bg=dynamic_cast<Drawable*>(a.o(1)); if(v->bg&&v->bg->type==9) v->bg=nullptr; return Val(); };
  N(VW,"setBackground(Landroid/graphics/drawable/Drawable;)V",setBg); N(VW,"setBackgroundDrawable(Landroid/graphics/drawable/Drawable;)V",setBg);
  N(VW,"setBackgroundColor(I)V",[](VM&vm,Args&a)->Val{ View* v=V(a.o(0)); Drawable* d=(Drawable*)vm.newObj("Landroid/graphics/drawable/ColorDrawable;"); d->type=1; d->color=(u32)a.i(1); d->hasColor=true; v->bg=d; return Val(); });
  N(VW,"setBackgroundResource(I)V",NOP);
  N(VW,"getBackground()Landroid/graphics/drawable/Drawable;",[](VM&,Args&a)->Val{ return R(V(a.o(0))->bg); });
  N(VW,"setVisibility(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->vis=a.i(1); return Val(); }); N(VW,"getVisibility()I",[](VM&,Args&a)->Val{ return I(V(a.o(0))->vis); });
  N(VW,"isShown()Z",[](VM&,Args&a)->Val{ for(View* v=V(a.o(0));v;v=v->parent) if(v->vis) return Z(false); return Z(true); });
  N(VW,"setAlpha(F)V",[](VM&,Args&a)->Val{ V(a.o(0))->alpha=a.f(1); return Val(); }); N(VW,"getAlpha()F",[](VM&,Args&a)->Val{ return F(V(a.o(0))->alpha); });
  N(VW,"setScaleX(F)V",[](VM&,Args&a)->Val{ V(a.o(0))->sx=a.f(1); return Val(); }); N(VW,"setScaleY(F)V",[](VM&,Args&a)->Val{ V(a.o(0))->sy=a.f(1); return Val(); });
  N(VW,"setTranslationX(F)V",[](VM&,Args&a)->Val{ V(a.o(0))->tx=a.f(1); return Val(); }); N(VW,"setTranslationY(F)V",[](VM&,Args&a)->Val{ V(a.o(0))->ty=a.f(1); return Val(); });
  N(VW,"getTranslationX()F",[](VM&,Args&a)->Val{ return F(V(a.o(0))->tx); }); N(VW,"getTranslationY()F",[](VM&,Args&a)->Val{ return F(V(a.o(0))->ty); });
  N(VW,"setX(F)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); v->tx=a.f(1)-v->x; return Val(); }); N(VW,"setY(F)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); v->ty=a.f(1)-v->y; return Val(); });
  N(VW,"getX()F",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); return F(v->x+v->tx); }); N(VW,"getY()F",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); return F(v->y+v->ty); });
  N(VW,"getLeft()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->x); }); N(VW,"getTop()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->y); }); N(VW,"getRight()I",[](VM&,Args&a)->Val{ View*v=V(a.o(0)); return I((s32)(v->x+v->w)); }); N(VW,"getBottom()I",[](VM&,Args&a)->Val{ View*v=V(a.o(0)); return I((s32)(v->y+v->h)); });
  N(VW,"getWidth()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->w); }); N(VW,"getHeight()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->h); });
  N(VW,"getMeasuredWidth()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->mw); }); N(VW,"getMeasuredHeight()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->mh); });
  N(VW,"measure(II)V",[](VM&,Args&a)->Val{ if(measureHook) measureHook(V(a.o(0)),a.i(1),a.i(2)); return Val(); });
  N("Landroid/view/View$MeasureSpec;","makeMeasureSpec(II)I",[](VM&,Args&a)->Val{ return I((a.i(0)&0x3fffffff)|(a.i(1)&(s32)0xc0000000)); });
  N("Landroid/view/View$MeasureSpec;","getSize(I)I",[](VM&,Args&a)->Val{ return I(a.i(0)&0x3fffffff); }); N("Landroid/view/View$MeasureSpec;","getMode(I)I",[](VM&,Args&a)->Val{ return I(a.i(0)&(s32)0xc0000000); });
  N(VW,"setOnClickListener(Landroid/view/View$OnClickListener;)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); v->click=a.o(1); v->clickable=true; return Val(); });
  N(VW,"setOnLongClickListener(Landroid/view/View$OnLongClickListener;)V",[](VM&,Args&a)->Val{ V(a.o(0))->longClick=a.o(1); return Val(); });
  N(VW,"setOnTouchListener(Landroid/view/View$OnTouchListener;)V",[](VM&,Args&a)->Val{ V(a.o(0))->touch=a.o(1); return Val(); });
  N(VW,"performClick()Z",[](VM&vm,Args&a)->Val{ View* v=V(a.o(0)); if(v->kind==K_CHECK){ v->checked=!v->checked; if(v->checkL) vm.callVirtual(v->checkL,"onCheckedChanged","(Landroid/widget/CompoundButton;Z)V",{R(v),Z(v->checked)}); } if(v->click){ vm.callVirtual(v->click,"onClick","(Landroid/view/View;)V",{R(v)}); return Z(true); } return Z(false); });
  N(VW,"callOnClick()Z",[](VM&vm,Args&a)->Val{ View* v=V(a.o(0)); if(v->click){ vm.callVirtual(v->click,"onClick","(Landroid/view/View;)V",{R(v)}); return Z(true); } return Z(false); });
  N(VW,"onTouchEvent(Landroid/view/MotionEvent;)Z",[](VM&vm,Args&a)->Val{ View* v=V(a.o(0)); Obj* e=a.o(1); s32 act=e&&e->extra?asI((*e->extra)["action"]):1; if(act==0) v->pressed=true; if(act==1||act==3){ bool was=v->pressed; v->pressed=false; if(act==1&&was){ if(v->kind==K_CHECK){ v->checked=!v->checked; if(v->checkL) vm.callVirtual(v->checkL,"onCheckedChanged","(Landroid/widget/CompoundButton;Z)V",{R(v),Z(v->checked)}); } if(v->click) vm.callVirtual(v->click,"onClick","(Landroid/view/View;)V",{R(v)}); } } return Z(v->clickable||v->click); });
  N(VW,"setTag(Ljava/lang/Object;)V",[](VM&,Args&a)->Val{ V(a.o(0))->tag=a.o(1); return Val(); }); N(VW,"getTag()Ljava/lang/Object;",[](VM&,Args&a)->Val{ return R(V(a.o(0))->tag); });
  N(VW,"setTag(ILjava/lang/Object;)V",[](VM&,Args&a)->Val{ V(a.o(0))->tags[a.i(1)]=a.o(2); return Val(); }); N(VW,"getTag(I)Ljava/lang/Object;",[](VM&,Args&a)->Val{ auto&t=V(a.o(0))->tags; auto it=t.find(a.i(1)); return R(it==t.end()?nullptr:it->second); });
  N(VW,"setId(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->id=a.i(1); return Val(); }); N(VW,"getId()I",[](VM&,Args&a)->Val{ return I(V(a.o(0))->id); });
  N(VW,"generateViewId()I",[](VM&,Args&)->Val{ static s32 n=0x1000000; return I(++n); });
  N(VW,"setEnabled(Z)V",[](VM&,Args&a)->Val{ V(a.o(0))->enabled=a.z(1); return Val(); }); N(VW,"isEnabled()Z",[](VM&,Args&a)->Val{ return Z(V(a.o(0))->enabled); });
  N(VW,"setClickable(Z)V",[](VM&,Args&a)->Val{ V(a.o(0))->clickable=a.z(1); return Val(); }); N(VW,"isClickable()Z",[](VM&,Args&a)->Val{ return Z(V(a.o(0))->clickable); });
  N(VW,"getContext()Landroid/content/Context;",[](VM&,Args&)->Val{ return R(theContext); }); N(VW,"getResources()Landroid/content/res/Resources;",[res](VM&,Args&)->Val{ return R(res()); });
  N(VW,"getParent()Landroid/view/ViewParent;",[](VM&,Args&a)->Val{ return R(V(a.o(0))->parent); });
  N(VW,"getRootView()Landroid/view/View;",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); while(v->parent) v=v->parent; return R(v); });
  N(VW,"post(Ljava/lang/Runnable;)Z",[](VM&,Args&a)->Val{ post(a.o(1),0); return Z(true); });
  N(VW,"postDelayed(Ljava/lang/Runnable;J)Z",[](VM&,Args&a)->Val{ post(a.o(1),(double)a.l(2)); return Z(true); });
  N(VW,"removeCallbacks(Ljava/lang/Runnable;)Z",[](VM&,Args&a)->Val{ for(size_t i=0;i<tasks.size();) if(tasks[i].runnable==a.o(1)) tasks.erase(tasks.begin()+i); else i++; return Z(true); });
  N(VW,"requestFocus()Z",[](VM&,Args&a)->Val{ focusView=V(a.o(0)); return Z(true); }); N(VW,"clearFocus()V",[](VM&,Args&a)->Val{ if(focusView==V(a.o(0))) focusView=nullptr; return Val(); });
  N(VW,"hasFocus()Z",[](VM&,Args&a)->Val{ return Z(focusView==V(a.o(0))); }); N(VW,"isFocused()Z",[](VM&,Args&a)->Val{ return Z(focusView==V(a.o(0))); });
  N(VW,"setMinimumHeight(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->minH=(float)a.i(1); return Val(); }); N(VW,"setMinimumWidth(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->minW=(float)a.i(1); return Val(); });
  N(VW,"getLocationOnScreen([I)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); float x=0,y=0; for(View* p=v;p;p=p->parent){ x+=p->x+p->tx; y+=p->y+p->ty; } Arr* o=(Arr*)a.o(1); if(o&&o->v.size()>=2){ o->v[0]=I((s32)x); o->v[1]=I((s32)y); } return Val(); });
  N(VW,"getLocationInWindow([I)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); float x=0,y=0; for(View* p=v;p;p=p->parent){ x+=p->x+p->tx; y+=p->y+p->ty; } Arr* o=(Arr*)a.o(1); if(o&&o->v.size()>=2){ o->v[0]=I((s32)x); o->v[1]=I((s32)y); } return Val(); });
  N(VW,"animate()Landroid/view/ViewPropertyAnimator;",[](VM&vm,Args&a)->Val{ Anim* an=(Anim*)vm.newObj("Landroid/view/ViewPropertyAnimator;"); an->target=V(a.o(0)); return R(an); });
  for(auto d:{"invalidate()V","requestLayout()V","postInvalidate()V","setFocusable(Z)V","setFocusableInTouchMode(Z)V","setElevation(F)V","setSystemUiVisibility(I)V","setLayerType(ILandroid/graphics/Paint;)V","setWillNotDraw(Z)V","setHapticFeedbackEnabled(Z)V","setOnFocusChangeListener(Landroid/view/View$OnFocusChangeListener;)V","setContentDescription(Ljava/lang/CharSequence;)V","bringToFront()V","setClipToOutline(Z)V","setOutlineProvider(Landroid/view/ViewOutlineProvider;)V","setRotation(F)V","setPivotX(F)V","setPivotY(F)V","setSelected(Z)V","setActivated(Z)V","setPressed(Z)V","setOnKeyListener(Landroid/view/View$OnKeyListener;)V","setDrawingCacheEnabled(Z)V","setOverScrollMode(I)V","setVerticalScrollBarEnabled(Z)V","setHorizontalScrollBarEnabled(Z)V","setScrollBarStyle(I)V","setSoundEffectsEnabled(Z)V","setKeepScreenOn(Z)V","setTextDirection(I)V","setLayoutDirection(I)V","setForeground(Landroid/graphics/drawable/Drawable;)V","setStateListAnimator(Landroid/animation/StateListAnimator;)V","setImportantForAccessibility(I)V","setFitsSystemWindows(Z)V","setTranslationZ(F)V","setOnGenericMotionListener(Landroid/view/View$OnGenericMotionListener;)V","setOnDragListener(Landroid/view/View$OnDragListener;)V","setLongClickable(Z)V","setOnSystemUiVisibilityChangeListener(Landroid/view/View$OnSystemUiVisibilityChangeListener;)V","setScrollContainer(Z)V","setNestedScrollingEnabled(Z)V"}) N(VW,d,NOP);
  N(VW,"performHapticFeedback(I)Z",[](VM&,Args&)->Val{ return Z(true); });
  N(VW,"getHandler()Landroid/os/Handler;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/os/Handler;")); });
  N(VW,"getScrollY()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->scrollY); }); N(VW,"getScrollX()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->scrollX); });
  N(VW,"scrollTo(II)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); v->scrollX=(float)a.i(1); v->scrollY=(float)a.i(2); return Val(); });
  N(VW,"scrollBy(II)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); v->scrollX+=(float)a.i(1); v->scrollY+=(float)a.i(2); return Val(); });
  N(VW,"findViewById(I)Landroid/view/View;",[](VM&,Args&a)->Val{ std::function<View*(View*)> f=[&](View* v)->View*{ if(v->id==a.i(1)) return v; for(View* k:v->kids) if(View* r=f(k)) return r; return nullptr; }; return R(f(V(a.o(0)))); });
  N(VW,"findViewWithTag(Ljava/lang/Object;)Landroid/view/View;",[](VM&vm,Args&a)->Val{ std::function<View*(View*)> f=[&](View* v)->View*{ if(v->tag&&vm.eq(v->tag,a.o(1))) return v; for(View* k:v->kids) if(View* r=f(k)) return r; return nullptr; }; return R(f(V(a.o(0)))); });
  // view groups
  const std::string VG="Landroid/view/ViewGroup;";
  N(VG,"addView(Landroid/view/View;)V",[](VM&vm,Args&a)->Val{ addChild(vm,V(a.o(0)),V(a.o(1)),-1,nullptr); return Val(); });
  N(VG,"addView(Landroid/view/View;I)V",[](VM&vm,Args&a)->Val{ addChild(vm,V(a.o(0)),V(a.o(1)),a.i(2),nullptr); return Val(); });
  N(VG,"addView(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V",[](VM&vm,Args&a)->Val{ addChild(vm,V(a.o(0)),V(a.o(1)),-1,a.o(2)); return Val(); });
  N(VG,"addView(Landroid/view/View;ILandroid/view/ViewGroup$LayoutParams;)V",[](VM&vm,Args&a)->Val{ addChild(vm,V(a.o(0)),V(a.o(1)),a.i(2),a.o(3)); return Val(); });
  N(VG,"addView(Landroid/view/View;II)V",[](VM&vm,Args&a)->Val{ Obj* lp=newLP(vm,"Landroid/view/ViewGroup$LayoutParams;",a.i(2),a.i(3)); addChild(vm,V(a.o(0)),V(a.o(1)),-1,lp); return Val(); });
  N(VG,"removeView(Landroid/view/View;)V",[](VM&,Args&a)->Val{ removeChild(V(a.o(0)),V(a.o(1))); return Val(); });
  N(VG,"removeViewAt(I)V",[](VM&,Args&a)->Val{ View* p=V(a.o(0)); if(a.i(1)>=0&&a.i(1)<(s32)p->kids.size()) removeChild(p,p->kids[a.i(1)]); return Val(); });
  N(VG,"removeAllViews()V",[](VM&,Args&a)->Val{ View* p=V(a.o(0)); for(View* k:p->kids) k->parent=nullptr; p->kids.clear(); return Val(); });
  N(VG,"removeAllViewsInLayout()V",[](VM&,Args&a)->Val{ View* p=V(a.o(0)); for(View* k:p->kids) k->parent=nullptr; p->kids.clear(); return Val(); });
  N(VG,"getChildAt(I)Landroid/view/View;",[](VM&,Args&a)->Val{ View* p=V(a.o(0)); s32 i=a.i(1); return R(i>=0&&i<(s32)p->kids.size()?p->kids[i]:nullptr); });
  N(VG,"getChildCount()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->kids.size()); });
  N(VG,"indexOfChild(Landroid/view/View;)I",[](VM&,Args&a)->Val{ View* p=V(a.o(0)); for(size_t i=0;i<p->kids.size();i++) if(p->kids[i]==a.o(1)) return I((s32)i); return I(-1); });
  N("Landroid/view/ViewParent;","requestDisallowInterceptTouchEvent(Z)V",NOP); N(VG,"requestDisallowInterceptTouchEvent(Z)V",NOP);
  for(auto d:{"setClipChildren(Z)V","setClipToPadding(Z)V","setMotionEventSplittingEnabled(Z)V","setDescendantFocusability(I)V","setLayoutTransition(Landroid/animation/LayoutTransition;)V"}) N(VG,d,NOP);
  const std::string LL="Landroid/widget/LinearLayout;";
  N(LL,"setOrientation(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->orient=a.i(1); return Val(); }); N(LL,"getOrientation()I",[](VM&,Args&a)->Val{ return I(V(a.o(0))->orient); });
  N(LL,"setGravity(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->gravity=a.i(1); return Val(); }); N(LL,"setWeightSum(F)V",[](VM&,Args&a)->Val{ V(a.o(0))->weightSum=a.f(1); return Val(); });
  for(auto d:{"setDividerDrawable(Landroid/graphics/drawable/Drawable;)V","setShowDividers(I)V","setBaselineAligned(Z)V","setDividerPadding(I)V","setHorizontalGravity(I)V","setVerticalGravity(I)V"}) N(LL,d,NOP);
  N("Landroid/widget/FrameLayout;","setForegroundGravity(I)V",NOP);
  N("Landroid/widget/RelativeLayout;","setGravity(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->gravity=a.i(1); return Val(); });
  // scroll views
  for(auto c:{"Landroid/widget/ScrollView;","Landroid/widget/HorizontalScrollView;"}){ N(c,"fullScroll(I)Z",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); if(a.i(1)==33||a.i(1)==17){ v->scrollY=0; v->scrollX=0; } else { v->scrollY=1e9f; v->scrollX=1e9f; } return Z(true); });
    N(c,"smoothScrollTo(II)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); v->scrollX=(float)a.i(1); v->scrollY=(float)a.i(2); return Val(); }); N(c,"setFillViewport(Z)V",NOP); N(c,"setSmoothScrollingEnabled(Z)V",NOP); }
  // flipper
  const std::string VF="Landroid/widget/ViewAnimator;";
  N(VF,"setDisplayedChild(I)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); s32 n=(s32)v->kids.size(); if(n) v->shown=((a.i(1)%n)+n)%n; return Val(); });
  N(VF,"getDisplayedChild()I",[](VM&,Args&a)->Val{ return I(V(a.o(0))->shown); });
  N(VF,"getCurrentView()Landroid/view/View;",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); return R(v->shown<(int)v->kids.size()?v->kids[v->shown]:nullptr); });
  N(VF,"showNext()V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); if(!v->kids.empty()) v->shown=(v->shown+1)%v->kids.size(); return Val(); });
  N(VF,"showPrevious()V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); if(!v->kids.empty()) v->shown=(v->shown+(int)v->kids.size()-1)%v->kids.size(); return Val(); });
  for(auto d:{"setInAnimation(Landroid/view/animation/Animation;)V","setOutAnimation(Landroid/view/animation/Animation;)V","setAnimateFirstView(Z)V"}) N(VF,d,NOP);
  for(auto d:{"setFlipInterval(I)V","startFlipping()V","stopFlipping()V","setAutoStart(Z)V"}) N("Landroid/widget/ViewFlipper;",d,NOP);
  // text
  const std::string TV="Landroid/widget/TextView;";
  N(TV,"setText(Ljava/lang/CharSequence;)V",[](VM&vm,Args&a)->Val{ View* v=V(a.o(0)); v->text=a.o(1)?vm.toStr(a.o(1)):u""; return Val(); });
  N(TV,"setText(Ljava/lang/CharSequence;Landroid/widget/TextView$BufferType;)V",[](VM&vm,Args&a)->Val{ V(a.o(0))->text=a.o(1)?vm.toStr(a.o(1)):u""; return Val(); });
  N(TV,"setText(I)V",NOP);
  N(TV,"append(Ljava/lang/CharSequence;)V",[](VM&vm,Args&a)->Val{ V(a.o(0))->text+=vm.toStr(a.o(1)); return Val(); });
  N(TV,"getText()Ljava/lang/CharSequence;",[](VM&vm,Args&a)->Val{ return R(vm.str(V(a.o(0))->text)); });
  N("Landroid/widget/EditText;","getText()Landroid/text/Editable;",[](VM&vm,Args&a)->Val{ return R(vm.str(V(a.o(0))->text)); });
  N(TV,"length()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->text.size()); });
  N(TV,"setTextColor(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->color=(u32)a.i(1); return Val(); }); N(TV,"setTextColor(Landroid/content/res/ColorStateList;)V",NOP);
  N(TV,"getCurrentTextColor()I",[](VM&,Args&a)->Val{ return I((s32)V(a.o(0))->color); });
  N(TV,"getTextColors()Landroid/content/res/ColorStateList;",[](VM&vm,Args&a)->Val{ Obj* c=vm.newObj("Landroid/content/res/ColorStateList;"); c->extra=new std::map<std::string,Val>; (*c->extra)["c"]=I((s32)V(a.o(0))->color); return R(c); });
  N("Landroid/content/res/ColorStateList;","getDefaultColor()I",[](VM&,Args&a)->Val{ return a.o(0)->extra?(*a.o(0)->extra)["c"]:I(0); });
  N("Landroid/content/res/ColorStateList;","valueOf(I)Landroid/content/res/ColorStateList;",[](VM&vm,Args&a)->Val{ Obj* c=vm.newObj("Landroid/content/res/ColorStateList;"); c->extra=new std::map<std::string,Val>; (*c->extra)["c"]=a.v[0]; return R(c); });
  N(TV,"setTextSize(F)V",[dn](VM&,Args&a)->Val{ V(a.o(0))->textSize=a.f(1)*dn; return Val(); });
  N(TV,"setTextSize(IF)V",[dn](VM&,Args&a)->Val{ s32 u=a.i(1); float s=a.f(2); V(a.o(0))->textSize=u==0?s:u==3?s*dn*160/72:s*dn; return Val(); });
  N(TV,"getTextSize()F",[](VM&,Args&a)->Val{ return F(V(a.o(0))->textSize); });
  N(TV,"setGravity(I)V",[](VM&,Args&a)->Val{ s32 g=a.i(1); if(!(g&7)) g|=3; if(!(g&0x70)) g|=0x30; V(a.o(0))->gravity=g; return Val(); }); N(TV,"getGravity()I",[](VM&,Args&a)->Val{ return I(V(a.o(0))->gravity); });
  N(TV,"setSingleLine(Z)V",[](VM&,Args&a)->Val{ V(a.o(0))->single=a.z(1); return Val(); }); N(TV,"setSingleLine()V",[](VM&,Args&a)->Val{ V(a.o(0))->single=true; return Val(); });
  N(TV,"setMaxLines(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->maxLines=a.i(1); return Val(); }); N(TV,"setLines(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->maxLines=a.i(1); return Val(); });
  N(TV,"setTypeface(Landroid/graphics/Typeface;)V",[](VM&,Args&a)->Val{ V(a.o(0))->face=dynamic_cast<Typeface*>(a.o(1)); return Val(); });
  N(TV,"setTypeface(Landroid/graphics/Typeface;I)V",[](VM&,Args&a)->Val{ V(a.o(0))->face=dynamic_cast<Typeface*>(a.o(1)); V(a.o(0))->faceStyle=a.i(2); return Val(); });
  N(TV,"getTypeface()Landroid/graphics/Typeface;",[](VM&,Args&a)->Val{ return R(V(a.o(0))->face); });
  N(TV,"setHint(Ljava/lang/CharSequence;)V",[](VM&vm,Args&a)->Val{ V(a.o(0))->hint=a.o(1)?vm.toStr(a.o(1)):u""; return Val(); });
  N(TV,"setHintTextColor(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->hintColor=(u32)a.i(1); return Val(); });
  N(TV,"setShadowLayer(FFFI)V",[](VM&,Args&a)->Val{ View* v=V(a.o(0)); v->shR=a.f(1); v->shDx=a.f(2); v->shDy=a.f(3); v->shC=(u32)a.i(4); return Val(); });
  N(TV,"getPaint()Landroid/text/TextPaint;",[](VM&vm,Args&a)->Val{ Obj* p=vm.newObj("Landroid/text/TextPaint;"); p->extra=new std::map<std::string,Val>; (*p->extra)["view"]=R(a.o(0)); return R(p); });
  N(TV,"setLetterSpacing(F)V",[](VM&,Args&a)->Val{ V(a.o(0))->letter=a.f(1); return Val(); });
  N(TV,"setAllCaps(Z)V",[](VM&,Args&a)->Val{ V(a.o(0))->caps=a.z(1); return Val(); });
  N(TV,"setMinHeight(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->minH=(float)a.i(1); return Val(); }); N(TV,"setMinWidth(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->minW=(float)a.i(1); return Val(); });
  N(TV,"setMinimumHeight(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->minH=(float)a.i(1); return Val(); }); N(TV,"setMinimumWidth(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->minW=(float)a.i(1); return Val(); });
  N(TV,"setSelection(I)V",NOP); N("Landroid/widget/EditText;","setSelection(I)V",NOP);
  for(auto d:{"setEllipsize(Landroid/text/TextUtils$TruncateAt;)V","setIncludeFontPadding(Z)V","setLineSpacing(FF)V","setMarqueeRepeatLimit(I)V","setHorizontallyScrolling(Z)V","setInputType(I)V","setImeOptions(I)V","setKeyListener(Landroid/text/method/KeyListener;)V","setCursorVisible(Z)V","setFilters([Landroid/text/InputFilter;)V","setMovementMethod(Landroid/text/method/MovementMethod;)V","setHighlightColor(I)V","setTextIsSelectable(Z)V","addTextChangedListener(Landroid/text/TextWatcher;)V","setMaxEms(I)V","setEms(I)V","setMaxWidth(I)V","setCompoundDrawables(Landroid/graphics/drawable/Drawable;Landroid/graphics/drawable/Drawable;Landroid/graphics/drawable/Drawable;Landroid/graphics/drawable/Drawable;)V","setCompoundDrawablePadding(I)V","setOnEditorActionListener(Landroid/widget/TextView$OnEditorActionListener;)V","setTextAlignment(I)V","setBreakStrategy(I)V","setLinkTextColor(I)V","setAutoLinkMask(I)V","setLinksClickable(Z)V","setTransformationMethod(Landroid/text/method/TransformationMethod;)V","setRawInputType(I)V","setShowSoftInputOnFocus(Z)V","setPaintFlags(I)V"}) N(TV,d,NOP);
  N("Landroid/text/method/DigitsKeyListener;","getInstance(Ljava/lang/String;)Landroid/text/method/DigitsKeyListener;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/text/method/DigitsKeyListener;")); });
  N("Landroid/text/method/LinkMovementMethod;","getInstance()Landroid/text/method/MovementMethod;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/text/method/LinkMovementMethod;")); });
  N("Landroid/text/SpannableString;","<init>(Ljava/lang/CharSequence;)V",[](VM&vm,Args&a)->Val{ ((Str*)a.o(0))->s=vm.toStr(a.o(1)); return Val(); }); N("Landroid/text/SpannableString;","setSpan(Ljava/lang/Object;III)V",NOP);
  vm.nmake["Landroid/text/SpannableString;"]=[]{ return new Str; };
  N("Landroid/text/style/ClickableSpan;","<init>()V",NOP);
  // check boxes
  const std::string CB="Landroid/widget/CompoundButton;";
  N(CB,"setChecked(Z)V",[](VM&vm,Args&a)->Val{ View* v=V(a.o(0)); bool c=a.z(1); if(c!=v->checked){ v->checked=c; if(v->checkL) vm.callVirtual(v->checkL,"onCheckedChanged","(Landroid/widget/CompoundButton;Z)V",{R(v),Z(c)}); } return Val(); });
  N(CB,"isChecked()Z",[](VM&,Args&a)->Val{ return Z(V(a.o(0))->checked); });
  N(CB,"toggle()V",[](VM&vm,Args&a)->Val{ View* v=V(a.o(0)); v->checked=!v->checked; if(v->checkL) vm.callVirtual(v->checkL,"onCheckedChanged","(Landroid/widget/CompoundButton;Z)V",{R(v),Z(v->checked)}); return Val(); });
  N(CB,"setOnCheckedChangeListener(Landroid/widget/CompoundButton$OnCheckedChangeListener;)V",[](VM&,Args&a)->Val{ V(a.o(0))->checkL=a.o(1); return Val(); });
  for(auto d:{"setButtonDrawable(Landroid/graphics/drawable/Drawable;)V","setButtonTintList(Landroid/content/res/ColorStateList;)V","setThumbTintList(Landroid/content/res/ColorStateList;)V","setTrackTintList(Landroid/content/res/ColorStateList;)V"}) N(CB,d,NOP);
  // images
  const std::string IV="Landroid/widget/ImageView;";
  N(IV,"setImageBitmap(Landroid/graphics/Bitmap;)V",[](VM&,Args&a)->Val{ V(a.o(0))->bitmap=dynamic_cast<Bitmap*>(a.o(1)); V(a.o(0))->imgD=nullptr; return Val(); });
  N(IV,"setImageDrawable(Landroid/graphics/drawable/Drawable;)V",[](VM&,Args&a)->Val{ V(a.o(0))->imgD=dynamic_cast<Drawable*>(a.o(1)); V(a.o(0))->bitmap=nullptr; return Val(); });
  N(IV,"getDrawable()Landroid/graphics/drawable/Drawable;",[](VM&vm,Args&a)->Val{ View* v=V(a.o(0)); if(v->imgD) return R(v->imgD); if(!v->bitmap) return Val(); Drawable* d=(Drawable*)vm.newObj("Landroid/graphics/drawable/BitmapDrawable;"); d->type=3; d->bmp=v->bitmap->img; d->bw=v->bitmap->w; d->bh=v->bitmap->h; return R(d); });
  N(IV,"setScaleType(Landroid/widget/ImageView$ScaleType;)V",[](VM&,Args&a)->Val{ V(a.o(0))->scaleType=a.o(1)&&a.o(1)->extra?asI((*a.o(1)->extra)["t"]):3; return Val(); });
  int st=0; for(auto n:{"MATRIX","FIT_XY","FIT_START","FIT_CENTER","FIT_END","CENTER","CENTER_CROP","CENTER_INSIDE"}){ int t=st++; ST("Landroid/widget/ImageView$ScaleType;",n,[&vm,t]{ Obj* o=vm.newObj("Landroid/widget/ImageView$ScaleType;"); o->extra=new std::map<std::string,Val>; (*o->extra)["t"]=I(t); return R(o); }); }
  for(auto d:{"setImageResource(I)V","setAdjustViewBounds(Z)V","setColorFilter(I)V","setImageAlpha(I)V","setMaxHeight(I)V","setMaxWidth(I)V"}) N(IV,d,NOP);
  // progress
  N("Landroid/widget/ProgressBar;","setProgress(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->progress=a.i(1); return Val(); }); N("Landroid/widget/ProgressBar;","getProgress()I",[](VM&,Args&a)->Val{ return I(V(a.o(0))->progress); });
  N("Landroid/widget/ProgressBar;","setMax(I)V",[](VM&,Args&a)->Val{ V(a.o(0))->maxProgress=a.i(1); return Val(); }); N("Landroid/widget/ProgressBar;","getMax()I",[](VM&,Args&a)->Val{ return I(V(a.o(0))->maxProgress); });
  for(auto d:{"setIndeterminate(Z)V","setProgressDrawable(Landroid/graphics/drawable/Drawable;)V","setIndeterminateDrawable(Landroid/graphics/drawable/Drawable;)V","setProgressTintList(Landroid/content/res/ColorStateList;)V"}) N("Landroid/widget/ProgressBar;",d,NOP);
  N("Landroid/widget/SeekBar;","setOnSeekBarChangeListener(Landroid/widget/SeekBar$OnSeekBarChangeListener;)V",[](VM&,Args&a)->Val{ V(a.o(0))->checkL=a.o(1); return Val(); });
  for(auto d:{"setThumb(Landroid/graphics/drawable/Drawable;)V","setThumbOffset(I)V"}) N("Landroid/widget/AbsSeekBar;",d,NOP);
  // list views (only shown, not filled from adapters)
  N("Landroid/widget/ListView;","setAdapter(Landroid/widget/ListAdapter;)V",[](VM&,Args&a)->Val{ V(a.o(0))->adapter=a.o(1); return Val(); });
  N("Landroid/widget/AdapterView;","setOnItemClickListener(Landroid/widget/AdapterView$OnItemClickListener;)V",[](VM&,Args&a)->Val{ V(a.o(0))->itemClick=a.o(1); return Val(); });
  for(auto d:{"setDivider(Landroid/graphics/drawable/Drawable;)V","setDividerHeight(I)V","setSelector(Landroid/graphics/drawable/Drawable;)V","setCacheColorHint(I)V"}) N("Landroid/widget/ListView;",d,NOP);
  // ---- animation ----
  const std::string PA="Landroid/view/ViewPropertyAnimator;"; auto An=[](Obj*o){ return (Anim*)o; };
  for(auto p:{"translationX","translationY","alpha","scaleX","scaleY","x","y"}){ std::string ps=p; N(PA,ps+"(F)"+PA,[ps,An](VM&,Args&a)->Val{ applyProp(An(a.o(0))->target,ps,a.f(1)); return R(a.o(0)); }); N(PA,ps+"By(F)"+PA,[ps,An](VM&,Args&a)->Val{ View* v=An(a.o(0))->target; float cur=ps=="alpha"?v->alpha:ps=="translationX"?v->tx:ps=="translationY"?v->ty:ps=="scaleX"?v->sx:v->sy; applyProp(v,ps,cur+a.f(1)); return R(a.o(0)); }); }
  for(auto d:{"setDuration(J)","setStartDelay(J)","setInterpolator(Landroid/animation/TimeInterpolator;)","rotation(F)","rotationBy(F)","setUpdateListener(Landroid/animation/ValueAnimator$AnimatorUpdateListener;)","withLayer()"}) N(PA,std::string(d)+PA,SELF);
  N(PA,"withEndAction(Ljava/lang/Runnable;)"+PA,[](VM&,Args&a)->Val{ post(a.o(1),0); return R(a.o(0)); }); N(PA,"withStartAction(Ljava/lang/Runnable;)"+PA,[](VM&,Args&a)->Val{ post(a.o(1),0); return R(a.o(0)); });
  N(PA,"setListener(Landroid/animation/Animator$AnimatorListener;)"+PA,[](VM&vm,Args&a)->Val{ if(a.o(1)){ Anim* fake=(Anim*)vm.newObj("Landroid/animation/ValueAnimator;"); fake->listener=a.o(1); startAnim(vm,fake); } return R(a.o(0)); });
  N(PA,"start()V",NOP); N(PA,"cancel()V",NOP);
  auto ofFloat=[An](VM&vm,Args&a)->Val{ Anim* an=(Anim*)vm.newObj("Landroid/animation/ObjectAnimator;"); an->target=V(a.o(0)); Arr* x=(Arr*)a.o(2); if(x&&!x->v.empty()){ for(auto&v:x->v) an->vals.push_back(asF(v)); an->props.push_back({U8(vm.toStr(a.o(1))),an->vals.back()}); } (void)An; return R(an); };
  N("Landroid/animation/ObjectAnimator;","ofFloat(Ljava/lang/Object;Ljava/lang/String;[F)Landroid/animation/ObjectAnimator;",ofFloat);
  N("Landroid/animation/ObjectAnimator;","ofInt(Ljava/lang/Object;Ljava/lang/String;[I)Landroid/animation/ObjectAnimator;",[](VM&vm,Args&a)->Val{ Anim* an=(Anim*)vm.newObj("Landroid/animation/ObjectAnimator;"); an->target=V(a.o(0)); Arr* x=(Arr*)a.o(2); if(x) for(auto&v:x->v) an->vals.push_back((float)asI(v)); return R(an); });
  N("Landroid/animation/ValueAnimator;","ofInt([I)Landroid/animation/ValueAnimator;",[](VM&vm,Args&a)->Val{ Anim* an=(Anim*)vm.newObj("Landroid/animation/ValueAnimator;"); Arr* x=(Arr*)a.o(0); if(x) for(auto&v:x->v) an->vals.push_back((float)asI(v)); if(!an->extra) an->extra=new std::map<std::string,Val>; (*an->extra)["int"]=I(1); return R(an); });
  N("Landroid/animation/ValueAnimator;","ofFloat([F)Landroid/animation/ValueAnimator;",[](VM&vm,Args&a)->Val{ Anim* an=(Anim*)vm.newObj("Landroid/animation/ValueAnimator;"); Arr* x=(Arr*)a.o(0); if(x) for(auto&v:x->v) an->vals.push_back(asF(v)); return R(an); });
  N("Landroid/animation/ValueAnimator;","getAnimatedValue()Ljava/lang/Object;",[An](VM&vm,Args&a)->Val{ Anim* an=An(a.o(0)); float v=an->vals.empty()?0:an->vals.back(); if(an->extra&&an->extra->count("int")) return R(boxI(vm,(s32)v)); return R(box(vm,"Ljava/lang/Float;",F(v))); });
  N("Landroid/animation/ValueAnimator;","getAnimatedFraction()F",[](VM&,Args&)->Val{ return F(1); });
  N("Landroid/animation/ValueAnimator;","addUpdateListener(Landroid/animation/ValueAnimator$AnimatorUpdateListener;)V",[An](VM&,Args&a)->Val{ An(a.o(0))->update=a.o(1); return Val(); });
  N("Landroid/animation/Animator;","addListener(Landroid/animation/Animator$AnimatorListener;)V",[An](VM&,Args&a)->Val{ An(a.o(0))->listener=a.o(1); return Val(); });
  N("Landroid/animation/Animator;","start()V",[An](VM&vm,Args&a)->Val{ startAnim(vm,An(a.o(0))); return Val(); });
  for(auto d:{"cancel()V","end()V","removeAllListeners()V","pause()V","resume()V"}) N("Landroid/animation/Animator;",d,NOP);
  N("Landroid/animation/Animator;","isRunning()Z",[](VM&,Args&)->Val{ return Z(false); });
  for(auto c:{"Landroid/animation/ValueAnimator;","Landroid/animation/ObjectAnimator;","Landroid/animation/AnimatorSet;"}){ std::string cs=c; N(cs,"setDuration(J)"+cs,SELF); N(cs,"setStartDelay(J)V",NOP); N(cs,"setInterpolator(Landroid/animation/TimeInterpolator;)V",NOP); N(cs,"setRepeatCount(I)V",NOP); N(cs,"setRepeatMode(I)V",NOP); N(cs,"setEvaluator(Landroid/animation/TypeEvaluator;)V",NOP); }
  N("Landroid/animation/ValueAnimator;","setDuration(J)Landroid/animation/Animator;",SELF); N("Landroid/animation/ObjectAnimator;","setDuration(J)Landroid/animation/ValueAnimator;",SELF);
  N("Landroid/animation/AnimatorSet;","<init>()V",NOP);
  N("Landroid/animation/AnimatorSet;","playTogether([Landroid/animation/Animator;)V",[An](VM&,Args&a)->Val{ if(auto x=dynamic_cast<Arr*>(a.o(1))) for(auto&v:x->v) An(a.o(0))->parts.push_back(v.r); return Val(); });
  N("Landroid/animation/AnimatorSet;","playSequentially([Landroid/animation/Animator;)V",[An](VM&,Args&a)->Val{ if(auto x=dynamic_cast<Arr*>(a.o(1))) for(auto&v:x->v) An(a.o(0))->parts.push_back(v.r); return Val(); });
  N("Landroid/animation/AnimatorSet;","play(Landroid/animation/Animator;)Landroid/animation/AnimatorSet$Builder;",[An](VM&vm,Args&a)->Val{ An(a.o(0))->parts.push_back(a.o(1)); Obj* b=vm.newObj("Landroid/animation/AnimatorSet$Builder;"); b->extra=new std::map<std::string,Val>; (*b->extra)["set"]=R(a.o(0)); return R(b); });
  for(auto d:{"with","before","after"}) N("Landroid/animation/AnimatorSet$Builder;",std::string(d)+"(Landroid/animation/Animator;)Landroid/animation/AnimatorSet$Builder;",[An](VM&,Args&a)->Val{ An((*a.o(0)->extra)["set"].r)->parts.push_back(a.o(1)); return R(a.o(0)); });
  for(auto c:{"Landroid/view/animation/AccelerateDecelerateInterpolator;","Landroid/view/animation/DecelerateInterpolator;","Landroid/view/animation/AccelerateInterpolator;","Landroid/view/animation/OvershootInterpolator;","Landroid/view/animation/LinearInterpolator;","Landroid/view/animation/BounceInterpolator;","Landroid/view/animation/AnticipateOvershootInterpolator;","Landroid/animation/AnimatorListenerAdapter;"}){ N(c,"<init>()V",NOP); N(c,"<init>(F)V",NOP); }
  for(auto c:{"Landroid/view/animation/AlphaAnimation;","Landroid/view/animation/TranslateAnimation;","Landroid/view/animation/ScaleAnimation;"}){ N(c,"<init>(FF)V",NOP); N(c,"<init>(FFFF)V",NOP); N(c,"<init>(IFIFIFIF)V",NOP); N(c,"setDuration(J)V",NOP); N(c,"setFillAfter(Z)V",NOP); }
  // ---- handler, looper ----
  N("Landroid/os/Handler;","<init>()V",NOP); N("Landroid/os/Handler;","<init>(Landroid/os/Looper;)V",NOP); N("Landroid/os/Handler;","<init>(Landroid/os/Looper;Landroid/os/Handler$Callback;)V",NOP);
  N("Landroid/os/Handler;","post(Ljava/lang/Runnable;)Z",[](VM&,Args&a)->Val{ post(a.o(1),0); return Z(true); });
  N("Landroid/os/Handler;","postDelayed(Ljava/lang/Runnable;J)Z",[](VM&,Args&a)->Val{ post(a.o(1),(double)a.l(2)); return Z(true); });
  N("Landroid/os/Handler;","removeCallbacks(Ljava/lang/Runnable;)V",[](VM&,Args&a)->Val{ for(size_t i=0;i<tasks.size();) if(tasks[i].runnable==a.o(1)) tasks.erase(tasks.begin()+i); else i++; return Val(); });
  N("Landroid/os/Handler;","removeCallbacksAndMessages(Ljava/lang/Object;)V",NOP);
  N("Landroid/os/Looper;","getMainLooper()Landroid/os/Looper;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/os/Looper;")); }); N("Landroid/os/Looper;","myLooper()Landroid/os/Looper;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/os/Looper;")); }); N("Landroid/os/Looper;","prepare()V",NOP);
  N("Landroid/os/Process;","myPid()I",[](VM&,Args&)->Val{ return I(1); });
  N("Landroid/os/SystemClock;","uptimeMillis()J",[](VM&,Args&)->Val{ return J((s64)nowMs()); }); N("Landroid/os/SystemClock;","elapsedRealtime()J",[](VM&,Args&)->Val{ return J((s64)nowMs()); });
  // ---- preferences ----
  const std::string SP="Landroid/content/SharedPreferences;"; auto P=[](Obj*o){ return (Prefs*)o; };
  N(SP,"getString(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;",[P](VM&vm,Args&a)->Val{ auto&m=P(a.o(0))->v; auto it=m.find(U8(vm.toStr(a.o(1)))); if(it==m.end()||it->second.first!='s') return a.v[2]; return R(vm.str(it->second.second)); });
  N(SP,"getInt(Ljava/lang/String;I)I",[P](VM&vm,Args&a)->Val{ auto&m=P(a.o(0))->v; auto it=m.find(U8(vm.toStr(a.o(1)))); if(it==m.end()) return a.v[2]; return I(atoi(U8(it->second.second).c_str())); });
  N(SP,"getLong(Ljava/lang/String;J)J",[P](VM&vm,Args&a)->Val{ auto&m=P(a.o(0))->v; auto it=m.find(U8(vm.toStr(a.o(1)))); if(it==m.end()) return a.v[2]; return J(atoll(U8(it->second.second).c_str())); });
  N(SP,"getFloat(Ljava/lang/String;F)F",[P](VM&vm,Args&a)->Val{ auto&m=P(a.o(0))->v; auto it=m.find(U8(vm.toStr(a.o(1)))); if(it==m.end()) return a.v[2]; return F((float)atof(U8(it->second.second).c_str())); });
  N(SP,"getBoolean(Ljava/lang/String;Z)Z",[P](VM&vm,Args&a)->Val{ auto&m=P(a.o(0))->v; auto it=m.find(U8(vm.toStr(a.o(1)))); if(it==m.end()) return a.v[2]; return Z(it->second.second==u"true"); });
  N(SP,"contains(Ljava/lang/String;)Z",[P](VM&vm,Args&a)->Val{ return Z(P(a.o(0))->v.count(U8(vm.toStr(a.o(1))))>0); });
  N(SP,"getAll()Ljava/util/Map;",[P](VM&vm,Args&a)->Val{ MapO* m=(MapO*)vm.newObj("Ljava/util/HashMap;"); for(auto&kv:P(a.o(0))->v){ Obj* val; char t=kv.second.first; std::string s=U8(kv.second.second); if(t=='i') val=boxI(vm,atoi(s.c_str())); else if(t=='l') val=box(vm,"Ljava/lang/Long;",J(atoll(s.c_str()))); else if(t=='f') val=box(vm,"Ljava/lang/Float;",F((float)atof(s.c_str()))); else if(t=='b') val=box(vm,"Ljava/lang/Boolean;",Z(s=="true")); else val=vm.str(kv.second.second); m->v.push_back({vm.str(kv.first),val}); } return R(m); });
  N(SP,"edit()Landroid/content/SharedPreferences$Editor;",[](VM&vm,Args&a)->Val{ Obj* e=vm.newObj("Landroid/content/SharedPreferences$Editor;"); e->extra=new std::map<std::string,Val>; (*e->extra)["p"]=R(a.o(0)); return R(e); });
  const std::string ED="Landroid/content/SharedPreferences$Editor;"; auto EP=[](Obj*o){ return (Prefs*)(*o->extra)["p"].r; };
  N(ED,"putString(Ljava/lang/String;Ljava/lang/String;)"+ED,[EP](VM&vm,Args&a)->Val{ EP(a.o(0))->v[U8(vm.toStr(a.o(1)))]={'s',a.o(2)?vm.toStr(a.o(2)):u""}; return R(a.o(0)); });
  N(ED,"putInt(Ljava/lang/String;I)"+ED,[EP](VM&vm,Args&a)->Val{ EP(a.o(0))->v[U8(vm.toStr(a.o(1)))]={'i',U16(std::to_string(a.i(2)))}; return R(a.o(0)); });
  N(ED,"putLong(Ljava/lang/String;J)"+ED,[EP](VM&vm,Args&a)->Val{ EP(a.o(0))->v[U8(vm.toStr(a.o(1)))]={'l',U16(std::to_string(a.l(2)))}; return R(a.o(0)); });
  N(ED,"putFloat(Ljava/lang/String;F)"+ED,[EP](VM&vm,Args&a)->Val{ EP(a.o(0))->v[U8(vm.toStr(a.o(1)))]={'f',U16(jnum(a.f(2),true))}; return R(a.o(0)); });
  N(ED,"putBoolean(Ljava/lang/String;Z)"+ED,[EP](VM&vm,Args&a)->Val{ EP(a.o(0))->v[U8(vm.toStr(a.o(1)))]={'b',a.z(2)?u"true":u"false"}; return R(a.o(0)); });
  N(ED,"remove(Ljava/lang/String;)"+ED,[EP](VM&vm,Args&a)->Val{ EP(a.o(0))->v.erase(U8(vm.toStr(a.o(1)))); return R(a.o(0)); });
  N(ED,"clear()"+ED,[EP](VM&,Args&a)->Val{ EP(a.o(0))->v.clear(); return R(a.o(0)); });
  N(ED,"apply()V",[EP](VM&,Args&a)->Val{ EP(a.o(0))->save(); return Val(); }); N(ED,"commit()Z",[EP](VM&,Args&a)->Val{ EP(a.o(0))->save(); return Z(true); });
  // ---- dialogs ----
  const std::string BD="Landroid/app/AlertDialog$Builder;"; auto Dg=[](Obj*o){ return (Dialog*)o; };
  N(BD,"<init>(Landroid/content/Context;)V",NOP); N(BD,"<init>(Landroid/content/Context;I)V",NOP);
  N(BD,"setTitle(Ljava/lang/CharSequence;)"+BD,[Dg](VM&vm,Args&a)->Val{ Dg(a.o(0))->title=a.o(1)?vm.toStr(a.o(1)):u""; return R(a.o(0)); });
  N(BD,"setMessage(Ljava/lang/CharSequence;)"+BD,[Dg](VM&vm,Args&a)->Val{ Dg(a.o(0))->message=a.o(1)?vm.toStr(a.o(1)):u""; return R(a.o(0)); });
  N(BD,"setItems([Ljava/lang/CharSequence;Landroid/content/DialogInterface$OnClickListener;)"+BD,[Dg](VM&vm,Args&a)->Val{ Dialog* d=Dg(a.o(0)); d->items.clear(); if(auto x=dynamic_cast<Arr*>(a.o(1))) for(auto&v:x->v) d->items.push_back(vm.toStr(v.r)); d->itemsL=a.o(2); return R(a.o(0)); });
  N(BD,"setMultiChoiceItems([Ljava/lang/CharSequence;[ZLandroid/content/DialogInterface$OnMultiChoiceClickListener;)"+BD,[Dg](VM&vm,Args&a)->Val{ Dialog* d=Dg(a.o(0)); d->items.clear(); d->checks.clear(); if(auto x=dynamic_cast<Arr*>(a.o(1))) for(auto&v:x->v) d->items.push_back(vm.toStr(v.r)); Arr* c=dynamic_cast<Arr*>(a.o(2)); d->boolArr=c; for(size_t i=0;i<d->items.size();i++) d->checks.push_back(c&&i<c->v.size()&&asI(c->v[i])); d->multiL=a.o(3); return R(a.o(0)); });
  N(BD,"setSingleChoiceItems([Ljava/lang/CharSequence;ILandroid/content/DialogInterface$OnClickListener;)"+BD,[Dg](VM&vm,Args&a)->Val{ Dialog* d=Dg(a.o(0)); d->items.clear(); if(auto x=dynamic_cast<Arr*>(a.o(1))) for(auto&v:x->v) d->items.push_back(vm.toStr(v.r)); d->itemsL=a.o(3); return R(a.o(0)); });
  N(BD,"setPositiveButton(Ljava/lang/CharSequence;Landroid/content/DialogInterface$OnClickListener;)"+BD,[Dg](VM&vm,Args&a)->Val{ Dg(a.o(0))->posText=vm.toStr(a.o(1)); Dg(a.o(0))->posL=a.o(2); return R(a.o(0)); });
  N(BD,"setNegativeButton(Ljava/lang/CharSequence;Landroid/content/DialogInterface$OnClickListener;)"+BD,[Dg](VM&vm,Args&a)->Val{ Dg(a.o(0))->negText=vm.toStr(a.o(1)); Dg(a.o(0))->negL=a.o(2); return R(a.o(0)); });
  N(BD,"setNeutralButton(Ljava/lang/CharSequence;Landroid/content/DialogInterface$OnClickListener;)"+BD,[Dg](VM&vm,Args&a)->Val{ Dg(a.o(0))->neuText=vm.toStr(a.o(1)); Dg(a.o(0))->neuL=a.o(2); return R(a.o(0)); });
  N(BD,"setView(Landroid/view/View;)"+BD,[Dg](VM&,Args&a)->Val{ Dg(a.o(0))->content=V(a.o(1)); return R(a.o(0)); });
  N(BD,"setCancelable(Z)"+BD,[Dg](VM&,Args&a)->Val{ Dg(a.o(0))->cancelable=a.z(1); return R(a.o(0)); });
  N(BD,"setOnDismissListener(Landroid/content/DialogInterface$OnDismissListener;)"+BD,SELF); N(BD,"setOnCancelListener(Landroid/content/DialogInterface$OnCancelListener;)"+BD,SELF); N(BD,"setIcon(I)"+BD,SELF);
  auto mkDialog=[Dg](VM&vm,Obj* b)->Dialog*{ Dialog* d=(Dialog*)vm.newObj("Landroid/app/AlertDialog;"); Dialog* s=Dg(b); d->title=s->title; d->message=s->message; d->items=s->items; d->checks=s->checks; d->itemsL=s->itemsL; d->multiL=s->multiL; d->posText=s->posText; d->negText=s->negText; d->neuText=s->neuText; d->posL=s->posL; d->negL=s->negL; d->neuL=s->neuL; d->content=s->content; d->cancelable=s->cancelable; d->boolArr=s->boolArr; return d; };
  N(BD,"create()Landroid/app/AlertDialog;",[mkDialog](VM&vm,Args&a)->Val{ return R(mkDialog(vm,a.o(0))); });
  N(BD,"show()Landroid/app/AlertDialog;",[mkDialog](VM&vm,Args&a)->Val{ Dialog* d=mkDialog(vm,a.o(0)); d->showing=true; dialogs.push_back(d); return R(d); });
  const std::string DL="Landroid/app/Dialog;";
  N(DL,"<init>(Landroid/content/Context;)V",NOP); N(DL,"<init>(Landroid/content/Context;I)V",NOP); N("Landroid/app/AlertDialog;","<init>(Landroid/content/Context;I)V",NOP); N("Landroid/app/AlertDialog;","<init>(Landroid/content/Context;)V",NOP);
  N(DL,"show()V",[Dg](VM&vm,Args&a)->Val{ Dialog* d=Dg(a.o(0)); if(d->showing) return Val(); if(d->k->f){ static std::set<Obj*> created; if(!created.count(d)){ created.insert(d); Method* m=vm.lookup(d->k,"onCreate(Landroid/os/Bundle;)V"); if(m&&!m->fn){ Args q; q.v={R(d),Val()}; vm.invoke(m,q); } } } d->showing=true; dialogs.push_back(d); return Val(); });
  auto dismiss=[Dg](VM&,Args&a)->Val{ Dialog* d=Dg(a.o(0)); d->showing=false; dialogs.erase(std::remove(dialogs.begin(),dialogs.end(),d),dialogs.end()); return Val(); };
  N(DL,"dismiss()V",dismiss); N(DL,"cancel()V",dismiss); N(DL,"hide()V",dismiss); N("Landroid/content/DialogInterface;","dismiss()V",dismiss); N("Landroid/content/DialogInterface;","cancel()V",dismiss);
  N(DL,"isShowing()Z",[Dg](VM&,Args&a)->Val{ return Z(Dg(a.o(0))->showing); });
  N(DL,"setContentView(Landroid/view/View;)V",[Dg](VM&,Args&a)->Val{ Dg(a.o(0))->content=V(a.o(1)); return Val(); });
  N(DL,"setTitle(Ljava/lang/CharSequence;)V",[Dg](VM&vm,Args&a)->Val{ Dg(a.o(0))->title=a.o(1)?vm.toStr(a.o(1)):u""; return Val(); });
  N("Landroid/app/AlertDialog;","setView(Landroid/view/View;)V",[Dg](VM&,Args&a)->Val{ Dg(a.o(0))->content=V(a.o(1)); return Val(); });
  N("Landroid/app/AlertDialog;","setMessage(Ljava/lang/CharSequence;)V",[Dg](VM&vm,Args&a)->Val{ Dg(a.o(0))->message=vm.toStr(a.o(1)); return Val(); });
  N(DL,"setCancelable(Z)V",[Dg](VM&,Args&a)->Val{ Dg(a.o(0))->cancelable=a.z(1); return Val(); });
  for(auto d:{"setCanceledOnTouchOutside(Z)V","onCreate(Landroid/os/Bundle;)V","requestWindowFeature(I)Z","setOnDismissListener(Landroid/content/DialogInterface$OnDismissListener;)V","setOnShowListener(Landroid/content/DialogInterface$OnShowListener;)V","setOnCancelListener(Landroid/content/DialogInterface$OnCancelListener;)V"}) N(DL,d,NOP);
  N("Landroid/app/AlertDialog;","getButton(I)Landroid/widget/Button;",[Dg](VM&vm,Args&a)->Val{ Dialog* d=Dg(a.o(0)); int i=-1-a.i(1); if(i<0||i>2) return Val(); if(!d->btn[i]) d->btn[i]=V(vm.alloc(vm.find("Landroid/widget/Button;"))); return R(d->btn[i]); });
  N(DL,"getWindow()Landroid/view/Window;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/view/Window;")); });
  N(DL,"getContext()Landroid/content/Context;",[](VM&,Args&)->Val{ return R(theContext); });
  // ---- window (MyDialogFragment.window) ----
  N("Landroid/view/Window;","setLayout(II)V",[](VM&,Args&a)->Val{ if(dhost.windowLayout) dhost.windowLayout(a.i(1),a.i(2)); return Val(); });
  for(auto d:{"setBackgroundDrawable(Landroid/graphics/drawable/Drawable;)V","setGravity(I)V","clearFlags(I)V","addFlags(I)V","setFlags(II)V","setType(I)V","setAttributes(Landroid/view/WindowManager$LayoutParams;)V","setDimAmount(F)V","setWindowAnimations(I)V","setSoftInputMode(I)V","setStatusBarColor(I)V","setNavigationBarColor(I)V","requestFeature(I)Z","setBackgroundDrawableResource(I)V"}) N("Landroid/view/Window;",d,NOP);
  N("Landroid/view/Window;","getAttributes()Landroid/view/WindowManager$LayoutParams;",[](VM&vm,Args&)->Val{ return R(newLP(vm,"Landroid/view/WindowManager$LayoutParams;",-1,-1)); });
  N("Landroid/view/Window;","getDecorView()Landroid/view/View;",[](VM&vm,Args&)->Val{ static Obj* d=vm.alloc(vm.find("Landroid/widget/FrameLayout;")); return R(d); });
  // ---- toast ----
  const std::string TO="Landroid/widget/Toast;";
  N(TO,"<init>(Landroid/content/Context;)V",NOP);
  N(TO,"makeText(Landroid/content/Context;Ljava/lang/CharSequence;I)Landroid/widget/Toast;",[](VM&vm,Args&a)->Val{ Obj* t=vm.newObj("Landroid/widget/Toast;"); t->extra=new std::map<std::string,Val>; (*t->extra)["text"]=R(vm.str(vm.toStr(a.o(1)))); return R(t); });
  N(TO,"setView(Landroid/view/View;)V",[](VM&,Args&a)->Val{ if(!a.o(0)->extra) a.o(0)->extra=new std::map<std::string,Val>; (*a.o(0)->extra)["view"]=R(a.o(1)); return Val(); });
  N(TO,"getView()Landroid/view/View;",[](VM&vm,Args&a)->Val{ Obj* t=a.o(0); if(t->extra&&t->extra->count("view")) return (*t->extra)["view"]; static View* dummy=(View*)vm.alloc(vm.find("Landroid/widget/LinearLayout;")); return R(dummy); });
  N(TO,"setText(Ljava/lang/CharSequence;)V",[](VM&vm,Args&a)->Val{ if(!a.o(0)->extra) a.o(0)->extra=new std::map<std::string,Val>; (*a.o(0)->extra)["text"]=R(vm.str(vm.toStr(a.o(1)))); return Val(); });
  for(auto d:{"setGravity(III)V","setDuration(I)V","cancel()V","setMargin(FF)V"}) N(TO,d,NOP);
  N(TO,"show()V",[](VM&vm,Args&a)->Val{ Obj* t=a.o(0); std::u16string first, rest; if(t->extra&&t->extra->count("view")){ int n=0; rest=viewText(vm,V((*t->extra)["view"].r),n,&first); } else if(t->extra&&t->extra->count("text")) rest=vm.toStr((*t->extra)["text"].r); if(dhost.toast) dhost.toast(first,rest); return Val(); });
  // ---- misc ----
  N("Landroid/view/MotionEvent;","getAction()I",[](VM&,Args&a)->Val{ return (*a.o(0)->extra)["action"]; }); N("Landroid/view/MotionEvent;","getActionMasked()I",[](VM&,Args&a)->Val{ return (*a.o(0)->extra)["action"]; });
  N("Landroid/view/MotionEvent;","getX()F",[](VM&,Args&a)->Val{ return (*a.o(0)->extra)["x"]; }); N("Landroid/view/MotionEvent;","getY()F",[](VM&,Args&a)->Val{ return (*a.o(0)->extra)["y"]; });
  N("Landroid/view/MotionEvent;","getRawX()F",[](VM&,Args&a)->Val{ return (*a.o(0)->extra)["rx"]; }); N("Landroid/view/MotionEvent;","getRawY()F",[](VM&,Args&a)->Val{ return (*a.o(0)->extra)["ry"]; });
  N("Landroid/view/MotionEvent;","getPointerCount()I",[](VM&,Args&)->Val{ return I(1); }); N("Landroid/view/MotionEvent;","getEventTime()J",[](VM&,Args&)->Val{ return J((s64)nowMs()); });
  N("Landroid/view/inputmethod/InputMethodManager;","hideSoftInputFromWindow(Landroid/os/IBinder;I)Z",[](VM&,Args&)->Val{ return Z(true); });
  N(VW,"getWindowToken()Landroid/os/IBinder;",[](VM&,Args&)->Val{ return Val(); });
  N("Landroid/util/Base64;","decode(Ljava/lang/String;I)[B",[](VM&vm,Args&a)->Val{ std::string s=U8(vm.toStr(a.o(0))); std::vector<u8> out; u32 acc=0; int bits=0; for(char c:s){ int v=c>='A'&&c<='Z'?c-'A':c>='a'&&c<='z'?c-'a'+26:c>='0'&&c<='9'?c-'0'+52:(c=='+'||c=='-')?62:(c=='/'||c=='_')?63:-1; if(v<0) continue; acc=(acc<<6)|v; bits+=6; if(bits>=8){ bits-=8; out.push_back((u8)(acc>>bits)); } } Arr* x=vm.arr("[B",out.size()); for(size_t i=0;i<out.size();i++) x->v[i]=I((s8)out[i]); return R(x); });
  N("Landroid/util/Base64;","encodeToString([BI)Ljava/lang/String;",[](VM&vm,Args&a)->Val{ static const char* t="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; Arr* x=(Arr*)a.o(0); std::string o; u32 acc=0; int bits=0; for(auto&v:x->v){ acc=(acc<<8)|(u8)asI(v); bits+=8; while(bits>=6){ bits-=6; o+=t[(acc>>bits)&63]; } } if(bits) o+=t[(acc<<(6-bits))&63]; while(o.size()%4) o+='='; return R(vm.str(o)); });
  N("Landroid/view/ViewConfiguration;","get(Landroid/content/Context;)Landroid/view/ViewConfiguration;",[](VM&vm,Args&)->Val{ return R(vm.newObj("Landroid/view/ViewConfiguration;")); });
  for(auto d:{"getScaledPagingTouchSlop()I","getScaledTouchSlop()I","getScaledDoubleTapSlop()I"}) N("Landroid/view/ViewConfiguration;",d,[dn](VM&,Args&)->Val{ return I((s32)(8*dn)); });
  N("Landroid/view/ViewConfiguration;","getScaledMinimumFlingVelocity()I",[dn](VM&,Args&)->Val{ return I((s32)(50*dn)); }); N("Landroid/view/ViewConfiguration;","getScaledMaximumFlingVelocity()I",[dn](VM&,Args&)->Val{ return I((s32)(8000*dn)); });
  N("Landroid/view/ViewConfiguration;","getTapTimeout()I",[](VM&,Args&)->Val{ return I(100); }); N("Landroid/view/ViewConfiguration;","getLongPressTimeout()I",[](VM&,Args&)->Val{ return I(500); });
}
}
#pragma pop_macro("D")
#pragma pop_macro("N")
