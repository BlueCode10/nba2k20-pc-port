// Android's AudioTrack, as FMOD uses it (org.fmod.AudioDevice), played through Windows waveOut
#pragma once
#include "libc.h"
#include <mmsystem.h>
struct AudioOut{ HWAVEOUT h=0; HANDLE ev=0; std::vector<WAVEHDR> hd; std::vector<std::vector<char>> buf; size_t next=0; int ch=0,rate=0; FILE*wav=0; u32 wavBytes=0; u64 blocks=0,gaps=0; double peakT=0; int peak=0;
  bool init(int c,int r,int len,int n){ close(); ch=c; rate=r; n=std::clamp(n,4,16); WAVEFORMATEX f{WAVE_FORMAT_PCM,(WORD)c,(DWORD)r,(DWORD)(r*c*2),(WORD)(c*2),16,0}; ev=CreateEventA(0,0,0,0); MMRESULT e=waveOutOpen(&h,WAVE_MAPPER,&f,(DWORD_PTR)ev,0,CALLBACK_EVENT); note("sound: %d channels, %d Hz, %d samples x %d buffers -> %s",c,r,len,n,e?"no Windows sound device":"playing"); if(e) h=0;
    hd.assign(n,WAVEHDR{}); buf.assign(n,{}); for(auto&x:hd) x.dwFlags=WHDR_DONE; next=0;
    if(const char*p=getenv("AUDIO_WAV")) if(!wav&&(wav=fopen(p,"wb"))){ u32 q[11]={0x46464952,0,0x45564157,0x20746d66,16,(u32)(1|c<<16),(u32)r,(u32)(r*c*2),(u32)(c*2|16<<16),0x61746164,0}; fwrite(q,1,44,wav); }
    return true; }
  void write(const char*d,int n){ if(n<=0) return; blocks++; { thread_local bool up=false; if(!up){ up=true; SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_HIGHEST); } } /* sound must never wait behind the game on a PC with few cores */ if(h&&blocks>hd.size()){ bool empty=true; for(auto&x:hd) if(!(x.dwFlags&WHDR_DONE)) empty=false; if(empty) gaps++; } for(int i=0;i+1<n;i+=2) peak=std::max(peak,abs((int)*(short*)(d+i))); if(now()-peakT>10){ std::lock_guard<std::mutex> g(logMx); printf("[%6.1f] sound: %llu blocks, loudest sample %d of 32767, ran dry %llu times\n",now(),(unsigned long long)blocks,peak,(unsigned long long)gaps); peakT=now(); peak=0; }
    if(wav&&wavBytes<200u<<20){ fwrite(d,1,n,wav); wavBytes+=n; if(blocks%32==0){ u32 a=wavBytes+36; fseek(wav,4,SEEK_SET); fwrite(&a,4,1,wav); fseek(wav,40,SEEK_SET); fwrite(&wavBytes,4,1,wav); fseek(wav,0,SEEK_END); fflush(wav); } }
    if(!h){ nap(double(n)/(rate*ch*2)); return; } auto&x=hd[next]; while(!(x.dwFlags&WHDR_DONE)) WaitForSingleObject(ev,100); if(x.dwFlags&WHDR_PREPARED) waveOutUnprepareHeader(h,&x,sizeof x); auto&b=buf[next]; b.assign(d,d+n); x=WAVEHDR{}; x.lpData=b.data(); x.dwBufferLength=n; waveOutPrepareHeader(h,&x,sizeof x); if(waveOutWrite(h,&x,sizeof x)){ x.dwFlags|=WHDR_DONE; nap(double(n)/(rate*ch*2)); } next=(next+1)%hd.size(); }
  void close(){ if(h){ waveOutReset(h); for(auto&x:hd) if(x.dwFlags&WHDR_PREPARED) waveOutUnprepareHeader(h,&x,sizeof x); waveOutClose(h); h=0; } if(ev){CloseHandle(ev);ev=0;} }
}; inline AudioOut audio;
struct JBytes{ std::vector<u8> d; };
