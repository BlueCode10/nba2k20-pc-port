#pragma once
// last-run.txt is the newest log; last-run-2.txt ... last-run-5.txt are the ones before it
#include <windows.h>
#include <string>
#include <cstdio>
namespace logs{
constexpr int KEEP=5;
inline std::string name(const std::string&dir,int i){ return dir+(i<2?"/last-run.txt":"/last-run-"+std::to_string(i)+".txt"); }
// call before a new log is made. While a game still writes to its log nothing is moved.
inline void rotate(const std::string&dir){
  std::string now=name(dir,1),tmp=dir+"/last-run-moving.txt"; WIN32_FILE_ATTRIBUTE_DATA a;
  if(!GetFileAttributesExA(now.c_str(),GetFileExInfoStandard,&a)||(!a.nFileSizeHigh&&!a.nFileSizeLow)) return;
  if(!MoveFileExA(now.c_str(),tmp.c_str(),MOVEFILE_REPLACE_EXISTING)) return;
  for(int i=KEEP;i>2;i--) MoveFileExA(name(dir,i-1).c_str(),name(dir,i).c_str(),MOVEFILE_REPLACE_EXISTING);
  MoveFileExA(tmp.c_str(),name(dir,2).c_str(),MOVEFILE_REPLACE_EXISTING); }
// first line of every log
inline void header(const char*version){ SYSTEMTIME t; GetLocalTime(&t); printf("NBA 2K20 PC port v%s, started %04d-%02d-%02d %02d:%02d:%02d\n",version,t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond); }
// the launcher adds this when the game is gone: some crashes end a program before it can write anything itself
inline void ended(const std::string&dir,unsigned long code){ FILE*f=fopen(name(dir,1).c_str(),"ab"); if(!f) return; SYSTEMTIME t; GetLocalTime(&t);
  fprintf(f,"\n==== the game ended at %02d:%02d:%02d, code %lx (%s)\n",t.wHour,t.wMinute,t.wSecond,code,code==0?"closed normally":code==3?"crashed, the lines above may say where":code==1?"stopped by itself or from outside":code==0xC0000005?"crashed without a report: bad memory access":code==0xC00000FD?"crashed without a report: out of stack":code==0xC0000409||code==0xC0000374?"crashed without a report: damaged memory":"stopped without a report"); fclose(f); }
}
