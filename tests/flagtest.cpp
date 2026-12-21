// ANDS with constants must keep its flags. usage: flagtest <case 0..5>
#include "core.h"
int main(int c,char**v){ struct{const char*n;std::vector<u32> k;u64 in,want;} t[]={
 {"x & all-ones, not zero",{0x92800001,0xEA010000,0x9A9F07E0,0xD65F03C0},5,1},{"x & all-ones, x zero",{0x92800001,0xEA010000,0x9A9F07E0,0xD65F03C0},0,0},
 {"all-ones & x",{0x92800001,0xEA000020,0x9A9F07E0,0xD65F03C0},5,1},{"x & 0 is zero",{0xD2800001,0xEA010000,0x9A9F17E0,0xD65F03C0},5,1},
 {"constant & constant is negative",{0x92800001,0x92800002,0xEA020020,0x9A9F57E0,0xD65F03C0},0,1},{"result value kept",{0x92800001,0xEA010000,0xD65F03C0},77,77}};
 auto&q=t[atoi(v[1])]; onFault=[](Cpu&,const std::string&m){printf("FAULT %s\n",m.c_str());}; u8*p=(u8*)VirtualAlloc(0,4096,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE); memcpy(p,q.k.data(),q.k.size()*4);
 Cpu cpu; me=&cpu; u64 r=cpu.run((u64)p,{q.in}); printf("%-34s got %llu want %llu %s\n",q.n,(unsigned long long)r,(unsigned long long)q.want,r==q.want?"ok":"WRONG"); return r!=q.want; }
