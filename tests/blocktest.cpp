// translates one block of the game's code and writes the machine code to a file. usage: blocktest <lib> <offset hex> <out>
#include "core.h"
int main(int c,char**v){ onFault=[](Cpu&c,const std::string&m){printf("stopped: %s\n",m.c_str());}; auto g=loadLib(v[1],"libnba2k20_clean_opt.so"); static Cpu cpu; me=&cpu; u64 a=(u64)g->base+strtoull(v[2],0,16); static u8 mem[1<<20]; for(int i=0;i<31;i++) cpu.x(i,(u64)mem+65536);
 cpu.jit->SetSP((u64)cpu.stack+500000); cpu.jit->SetPC(a);
 cpu.x(0,0); static u64 at=a; CreateThread(0,0,[](void*)->DWORD{Sleep(50);cpu.jit->HaltExecution();return 0;},0,0,0);  cpu.jit->Run();
 static const char*out=v[3]; cpu.jit->VisitBlocks([](void*,u64 l,const void*p,size_t n){ u64 pc=u64(i64(l<<8)>>8); if(pc==at&&n>200){ FILE*f=fopen(out,"wb"); fwrite(p,1,n,f); fclose(f); printf("%zu bytes\n",n);} },0); }
