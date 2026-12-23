// Decodes every PNG in a folder and prints a CRC-32 of the pixels and the time. usage: pngtest <folder>
#include <windows.h>
#include <cstdio>
#include <memory>
#include <string>
#include <cstdlib>
#include "png.h"
int main(int,char**v){ std::string d=v[1]; WIN32_FIND_DATAA f; HANDLE h=FindFirstFileA((d+"/*.png").c_str(),&f); LARGE_INTEGER q; QueryPerformanceFrequency(&q); if(h==INVALID_HANDLE_VALUE) return 1; do{ FILE*x=fopen((d+"/"+f.cFileName).c_str(),"rb"); std::vector<uint8_t> b(f.nFileSizeLow),o; fread(b.data(),1,b.size(),x); fclose(x); LARGE_INTEGER s,e; QueryPerformanceCounter(&s); png::Head k; bool ok=png::decode(b,k,o); QueryPerformanceCounter(&e); static uint32_t T[256]; if(!T[1]) for(uint32_t i=0;i<256;i++){ uint32_t r=i; for(int j=0;j<8;j++) r=r>>1^(r&1?0xEDB88320u:0); T[i]=r; } uint32_t c=~0u; for(uint8_t t:o) c=c>>8^T[(c^t)&255]; c=~c; printf("%s\t%d\t%d\t%d\t%016llx\t%.2f\n",f.cFileName,ok,k.w,k.h,(unsigned long long)c,(e.QuadPart-s.QuadPart)*1e3/q.QuadPart); }while(FindNextFileA(h,&f)); }
