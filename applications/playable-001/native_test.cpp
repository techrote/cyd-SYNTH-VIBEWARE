#ifdef NDEBUG
#undef NDEBUG // This stress executable always evaluates its assertions.
#endif
#include <array>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <new>
#include <chrono>
extern "C" void* vi_new();
extern "C" void vi_delete(void*);
extern "C" void vi_select(void*,unsigned);
extern "C" void vi_contact(void*,unsigned,int,int);
extern "C" void vi_cancel(void*);
extern "C" void vi_block(void*,int16_t*);
extern "C" void vi_frame(void*,uint16_t*);
static bool guard=false;
static unsigned allocations=0;
void* operator new(std::size_t n){if(guard)++allocations;if(auto* p=std::malloc(n?n:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t n){return ::operator new(n);}
void* operator new(std::size_t n,const std::nothrow_t&) noexcept{try{return ::operator new(n);}catch(...){return nullptr;}}
void operator delete(void* p) noexcept{std::free(p);}
void operator delete[](void* p) noexcept{std::free(p);}
void operator delete(void* p,std::size_t) noexcept{std::free(p);}
void operator delete[](void* p,std::size_t) noexcept{std::free(p);}
void operator delete(void* p,const std::nothrow_t&) noexcept{std::free(p);}
int main(){
 auto* a=vi_new();assert(a);std::array<int16_t,256> pcm{};std::array<uint16_t,76800> frame{};
 using Clock=std::chrono::steady_clock;
 for(unsigned id=0;id<5;++id){
  vi_select(a,id);vi_contact(a,0,0,0);unsigned nonzero=0;long long maximum=0;
  guard=true;
  for(unsigned k=0;k<11250;++k){
   if(id==1){if(k==0)vi_contact(a,1,20,225);else if(k==1)vi_contact(a,0,0,0);}
   else if(k%300==280)vi_contact(a,0,0,0);
   else if(k%300<280)vi_contact(a,1,40+int(k%180),80+int(k%80));
   const auto start=Clock::now();vi_block(a,pcm.data());
   const auto ns=std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now()-start).count();if(ns>maximum)maximum=ns;
   for(unsigned s=0;s<pcm.size();s+=2){assert(pcm[s]==pcm[s+1]);nonzero+=pcm[s]!=0;}
   if(k%6==0)vi_frame(a,frame.data());
  }
  vi_cancel(a);vi_block(a,pcm.data());for(unsigned k=0;k<20;++k)vi_block(a,pcm.data());
  for(auto v:pcm)assert(v==0);
  guard=false;assert(allocations==0);assert(nonzero>0);
  std::printf("instrument %u: 60 s digital PCM, %u nonzero mono samples; max block %.2f us\n",id,nonzero,double(maximum)/1000.0);
 }
 vi_delete(a);std::printf("300 s cumulative native stress; ordinary C++ new/new[] after initialization: %u\n",allocations);
}
