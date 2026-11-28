#include "common/speech.hpp"
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <thread>

struct Stamp {
    std::uint32_t a=0,b=0,c=0,d=0,e=0,f=0,g=0,h=0;
};

int main(){
    ttsart::Exchange<Stamp> exchange;
    std::atomic<bool> done{false};
    std::atomic<unsigned> failures{0};
    std::thread writer([&]{
        for(std::uint32_t i=1;i<=500000u;++i)exchange.publish({i,i,i,i,i,i,i,i});
        done.store(true,std::memory_order_release);
    });
    std::thread reader([&]{
        Stamp s{};
        while(!done.load(std::memory_order_acquire)){
            if(exchange.read(s)){
                if(!(s.a==s.b&&s.b==s.c&&s.c==s.d&&s.d==s.e&&s.e==s.f&&s.f==s.g&&s.g==s.h))
                    failures.fetch_add(1,std::memory_order_relaxed);
            }
        }
        for(unsigned i=0;i<64;++i)if(exchange.read(s)){
            if(!(s.a==s.b&&s.b==s.c&&s.c==s.d&&s.d==s.e&&s.e==s.f&&s.f==s.g&&s.g==s.h))
                failures.fetch_add(1,std::memory_order_relaxed);
        }
    });
    writer.join();reader.join();
    if(failures.load()!=0){std::cerr<<"EXCHANGE FAIL torn snapshots="<<failures.load()<<"\n";return 2;}
    std::cout<<"EXCHANGE PASS 500000 publications, no torn snapshot\n";
    return 0;
}
