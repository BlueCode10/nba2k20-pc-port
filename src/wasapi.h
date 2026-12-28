// Sound straight into Windows' own audio buffer (WASAPI, shared mode). waveOut needs a helper thread inside this process to pass the sound on;
// on a busy PC it came too late and pieces of sound went missing although our queue was full. Here Windows takes the sound itself.
#pragma once
#include <windows.h>
#include <objbase.h>
#include <mmsystem.h>
namespace wasapi{
#define M(n) virtual HRESULT WINAPI n
struct Unk{ virtual HRESULT WINAPI QueryInterface(REFIID,void**)=0; virtual ULONG WINAPI AddRef()=0; virtual ULONG WINAPI Release()=0; };
struct Device:Unk{ M(Activate)(REFIID,DWORD,void*,void**)=0; M(OpenPropertyStore)(DWORD,void**)=0; M(GetId)(LPWSTR*)=0; M(GetState)(DWORD*)=0; };
struct Devices:Unk{ M(EnumAudioEndpoints)(int,DWORD,void**)=0; M(GetDefaultAudioEndpoint)(int,int,Device**)=0; M(GetDevice)(LPCWSTR,Device**)=0; M(a)(void*)=0; M(b)(void*)=0; };
struct Client:Unk{ M(Initialize)(int,DWORD,long long,long long,const WAVEFORMATEX*,const GUID*)=0; M(GetBufferSize)(UINT32*)=0; M(GetStreamLatency)(long long*)=0; M(GetCurrentPadding)(UINT32*)=0; M(IsFormatSupported)(int,const WAVEFORMATEX*,WAVEFORMATEX**)=0; M(GetMixFormat)(WAVEFORMATEX**)=0; M(GetDevicePeriod)(long long*,long long*)=0; M(Start)()=0; M(Stop)()=0; M(Reset)()=0; M(SetEventHandle)(HANDLE)=0; M(GetService)(REFIID,void**)=0; };
inline bool muted(){ static bool m=getenv("MUTE")&&printf("sound: silent, this is a test\n"); return m; } // tests run without sound
struct Render:Unk{ M(GetBuffer)(UINT32,BYTE**)=0; M(ReleaseBuffer)(UINT32,DWORD)=0; };
#undef M
static const GUID CLS={0xBCDE0395,0xE52F,0x467C,{0x8E,0x3D,0xC4,0x57,0x92,0x91,0x69,0x2E}},IDE={0xA95664D2,0x9614,0x4F35,{0xA7,0x46,0xDE,0x8D,0xB6,0x36,0x17,0xE6}},IDC={0x1CB9AD4C,0xDBFA,0x4C32,{0xB1,0x78,0xC2,0xF5,0x68,0xA7,0x03,0xB2}},IDR={0xF294ACFC,0x3146,0x4483,{0xA7,0xBF,0xAD,0xDC,0xA7,0xC2,0x60,0xE2}};
struct Out{ Devices*all=0; Device*dev=0; Client*cl=0; Render*re=0; std::wstring id; UINT32 cap=0,target=0; int ch=0,rate=0; bool running=false; double checked=0,last=0,retry=0; HRESULT err=0;
  static std::wstring name(Device*d){ LPWSTR s=0; std::wstring r; if(d&&SUCCEEDED(d->GetId(&s))&&s){ r=s; CoTaskMemFree(s); } return r; }
  template<class T> static void drop(T*&p){ if(p){ p->Release(); p=0; } }
  void close(){ if(cl&&running) cl->Stop(); running=false; drop(re); drop(cl); drop(dev); }
  bool open(int c,int r){ close(); ch=c; rate=r; if(!all&&FAILED(err=CoCreateInstance(CLS,0,CLSCTX_ALL,IDE,(void**)&all))) return false; if(FAILED(err=all->GetDefaultAudioEndpoint(0,1,&dev))){ dev=0; return false; } id=name(dev);
    WAVEFORMATEX f{WAVE_FORMAT_PCM,(WORD)c,(DWORD)r,(DWORD)(r*c*2),(WORD)(c*2),16,0}; if(FAILED(err=dev->Activate(IDC,CLSCTX_ALL,0,(void**)&cl))||FAILED(err=cl->Initialize(0,0x80000000|0x08000000/*Windows converts to the device's format*/,5000000,0,&f,0))||FAILED(err=cl->GetBufferSize(&cap))||FAILED(err=cl->GetService(IDR,(void**)&re))){ close(); return false; } return true; }
  // -1: the device is gone; else the sound that was still waiting, in frames
  int queued(){ UINT32 p=0; if(!cl||FAILED(err=cl->GetCurrentPadding(&p))) return -1; return (int)p; }
  bool put(const char*d,UINT32 n){ BYTE*b=0; if(FAILED(err=re->GetBuffer(n,&b))) return false; if(muted()) memset(b,0,n*ch*2); else memcpy(b,d,n*ch*2); if(FAILED(err=re->ReleaseBuffer(n,0))) return false; if(!running){ if(FAILED(err=cl->Start())) return false; running=true; } return true; }
  bool moved(){ Device*d=0; if(FAILED(all->GetDefaultAudioEndpoint(0,1,&d))) return false; bool m=name(d)!=id; d->Release(); return m; } // other speakers or headphones were chosen
};
// the thread that feeds the sound gets the turn it needs from Windows' multimedia scheduler
inline bool boost(){ HMODULE m=LoadLibraryExA("avrt.dll",0,LOAD_LIBRARY_SEARCH_SYSTEM32); auto f=m?(HANDLE(WINAPI*)(LPCWSTR,DWORD*))(void*)GetProcAddress(m,"AvSetMmThreadCharacteristicsW"):0; DWORD k=0; return f&&f(L"Audio",&k); }
}
