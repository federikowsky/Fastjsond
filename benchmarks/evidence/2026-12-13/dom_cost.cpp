#include "api.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <string>
#include <cstring>
#include <cstdint>
static unsigned long long events,bytes;
#ifdef COUNT_NEW
void *operator new(std::size_t n) { if (void *p=std::malloc(n?n:1)) {++events;bytes+=n;return p;} throw std::bad_alloc(); }
void *operator new[](std::size_t n) {return ::operator new(n);}
void operator delete(void*p) noexcept {std::free(p);}
void operator delete[](void*p) noexcept {std::free(p);}
void operator delete(void*p,std::size_t) noexcept {std::free(p);}
void operator delete[](void*p,std::size_t) noexcept {std::free(p);}
#endif
int main(int argc,char**argv){
 if(argc!=4)return 2;
 bool overlap=!strcmp(argv[1],"overlap"); size_t payload=std::strtoul(argv[2],nullptr,10); int n=std::atoi(argv[3]);
 std::string pad(payload,'x'), a="{\"n\":17,\"s\":\""+pad+"\"}", b="{\"n\":42,\"s\":\""+pad+"\"}";
 auto parser=fj_parser_new(0); if(!parser)return 2;
 auto read=[](fj_document d){fj_value v{};int64_t x=-1;return fj_value_get_field_len(fj_document_root(d),"n",1,&v)==FJ_SUCCESS&&fj_value_get_int64(v,&x)==FJ_SUCCESS?x:int64_t(-1);};
 unsigned long long errors=0,sum=0;
 auto step=[&]{fj_document x=nullptr,y=nullptr;
  if(fj_parser_parse(parser,a.c_str(),a.size(),&x)!=FJ_SUCCESS)std::abort();
  int64_t first=0;
  if(!overlap){first=read(x);fj_document_free(x);}
  if(fj_parser_parse(parser,b.c_str(),b.size(),&y)!=FJ_SUCCESS)std::abort();
  if(overlap){first=read(x);fj_document_free(x);}
  auto second=read(y);fj_document_free(y);errors+=(first!=17||second!=42);sum+=first+second;};
 for(int i=0;i<1000;i++)step(); errors=0;sum=0; events=bytes=0;
 auto start=std::chrono::steady_clock::now(); for(int i=0;i<n;i++)step();
 auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now()-start).count();
 auto ev=events,sz=bytes;fj_parser_free(parser);
 std::printf("%d,%lld,%llu,%llu,%llu,%llu\n",n,(long long)ns,errors,sum,ev,sz);return 0;
}
