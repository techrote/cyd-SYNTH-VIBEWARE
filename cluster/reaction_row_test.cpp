#include "reaction.hpp"
#define ReactionField ReferenceField
#include "original.hpp"
#undef ReactionField
#include <chrono>
#include <cstdlib>
#include <iostream>
using namespace cluster::spatial;
static void check(bool b){if(!b){std::cerr<<"mismatch\n";std::exit(1);}}
int main(){
    ReactionField candidate;ReferenceField reference;
    ReactionField::Checkpoint a{},b{};
    uint32_t rng=17;
    uint64_t ca=0,cb=0;
    using clock=std::chrono::steady_clock;
    for(unsigned scene=0;scene<9;++scene){
        if(scene){for(std::size_t i=0;i<a.size();i+=2){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;auto v=rng%4097u;a[i]=uint8_t(v);a[i+1]=uint8_t(v>>8);}check(candidate.restore_checkpoint(scene*17-1,a));check(reference.restore_checkpoint(scene*17-1,a));}
        for(unsigned j=0;j<128;++j){
            auto c=[&]{auto start=clock::now();check(candidate.advance());ca+=uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(clock::now()-start).count());};
            auto r=[&]{auto start=clock::now();check(reference.advance());cb+=uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(clock::now()-start).count());};
            if(j%2){c();r();}else{r();c();}
            check(candidate.sequence()==reference.sequence()&&candidate.pixels()==reference.pixels());
            check(candidate.export_checkpoint(a)&&reference.export_checkpoint(b)&&a==b);
        }
    }
    check(candidate.begin()&&reference.begin());auto pixels=candidate.pixels();
    for(unsigned i=0;i<ReactionField::slices_per_tick;++i){bool end=candidate.slice();check(end==reference.slice());check(candidate.pixels()==reference.pixels());if(!end)check(candidate.pixels()==pixels);}
    check(candidate.export_checkpoint(a)&&reference.export_checkpoint(b)&&a==b);
    std::cout<<"PASS 1152 exact full checkpoints, slice publication; candidate_ns="<<ca<<" reference_ns="<<cb<<" size="<<sizeof(candidate)<<" reference_size="<<sizeof(reference)<<'\n';
}
