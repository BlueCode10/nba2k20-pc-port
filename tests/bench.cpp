#include "core.h"
int main(int c,char**v){ std::string d=v[1]; setvbuf(stdout,0,_IONBF,0);
  onFault=[](Cpu&c,const std::string&m){ printf("FAULT %s\n",m.c_str()); for(u64 a:c.trace()) printf("   %s\n",where(a).c_str()); };
  def("malloc",[](u64 n)->void*{return malloc(n);}); def("free",[](void*p){free(p);}); def("memcpy",[](void*a,void*b,u64 n)->void*{return memcpy(a,b,n);}); def("memset",[](void*a,int b,u64 n)->void*{return memset(a,b,n);});
  auto g=loadLib(d+"/libnba2k20_clean_opt.so","libnba2k20_clean_opt.so"); loadLib(d+"/libc++_shared.so","libc++_shared.so"); loadLib(d+"/libfmod.so","libfmod.so"); relocate();
  FILE*f=fopen((d+"/libnba2k20_clean_opt.so").c_str(),"rb"); u64 n=4<<20; u8*s=(u8*)malloc(n),*o=(u8*)malloc(n*2); fseek(f,0x1000000,0); fread(s,1,n,f); 
  Cpu cpu; me=&cpu; for(int k=0;k<3;k++){ u64 ol=n*2; double t=now(); u64 r=cpu.run(g->exp["z_compress2"],{(u64)o,(u64)&ol,(u64)s,n,6}); double a=now()-t; t=now(); u32 cr=0; for(int i=0;i<10;i++) cr=cpu.run(g->exp["z_crc32"],{0,(u64)s,n}); double b=now()-t; printf("compress 4 MB: %.3f s (result %d, %llu bytes) | checksum 40 MB: %.3f s (%08x)\n",a,(int)r,(unsigned long long)ol,b,cr); if(k==2){FILE*z=fopen("bench.z","wb");fwrite(o,1,ol,z);fclose(z);} } }
