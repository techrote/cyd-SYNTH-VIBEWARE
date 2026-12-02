#include "reaction.hpp"
#define ReactionField ReferenceField
#include "original.hpp"
#undef ReactionField
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <vector>
using namespace cluster::spatial;
static void require(bool ok, const char* msg){if(!ok){std::cerr<<"FAIL "<<msg<<'\n';std::exit(1);}}
using CP=ReactionField::Checkpoint;
static void put(CP& a,size_t i,unsigned v){a[2*i]=uint8_t(v);a[2*i+1]=uint8_t(v>>8);}
static uint32_t random32(uint32_t& r){r^=r<<13;r^=r>>17;r^=r<<5;return r;}
static void parity(ReactionField& c, ReferenceField& r){
    CP a{},b{};
    require(c.sequence()==r.sequence()&&c.busy()==r.busy()&&c.pixels()==r.pixels(),"state/pixel parity");
    require(c.bounded()&&r.bounded(),"bounds");
    require(c.export_checkpoint(a)&&r.export_checkpoint(b)&&a==b,"checkpoint parity");
}
int main(int argc,char**){
    ReactionField c; ReferenceField r; CP state{},a{},b{}; uint32_t seed=0x9ea8b17u;
    if(argc==1){
        static_assert(sizeof(ReactionField)==sizeof(ReferenceField));
        unsigned completed=0,aborted=0,slices=0;
        for(unsigned scene=0;scene<32;++scene){
            for(size_t i=0;i<2*ReactionField::lattice_cells;++i){
                unsigned x=unsigned(i%64),y=unsigned(i/64%48); bool edge=x==0||x==63||y==0||y==47;
                unsigned v=scene%4==0?(edge?4096:0):scene%4==1?(edge?0:4096):scene%4==2?((x+y)%2?4096:0):random32(seed)%4097;
                put(state,i,v);
            }
            uint32_t seq=scene==31?UINT32_MAX-1:scene*17+15;
            require(c.restore_checkpoint(seq,state)&&r.restore_checkpoint(seq,state),"restore");parity(c,r);
            const unsigned ticks=scene==31?1:32;
            for(unsigned tick=0;tick<ticks;++tick){
                auto published=c.pixels();auto previous=c.sequence();
                require(c.begin()&&r.begin(),"begin");
                require(!c.begin()&&!r.begin()&&!c.advance()&&!r.advance(),"busy reject");
                unsigned stop=1+random32(seed)%24;
                for(unsigned s=0;s<ReactionField::slices_per_tick;++s){
                    bool e=c.slice(),f=r.slice();++slices;
                    require(e==f&&e==(s+1==ReactionField::slices_per_tick),"slice publication");
                    require(c.pixels()==r.pixels(),"slice pixels");
                    if(!e){
                        require(c.pixels()==published&&c.sequence()==previous&&r.sequence()==previous,"premature publication");
                        a.fill(0xa5);b=a;require(!c.export_checkpoint(a)&&!r.export_checkpoint(b)&&a==b&&a[0]==0xa5&&a.back()==0xa5,"busy export mutation");
                        if(s+1==stop){
                            CP bad=state;put(bad,2*ReactionField::lattice_cells-1,4097);
                            require(!c.restore_checkpoint(previous,bad)&&!r.restore_checkpoint(previous,bad),"invalid restore accepted");
                            require(!c.restore_checkpoint(UINT32_MAX,state)&&!r.restore_checkpoint(UINT32_MAX,state),"max restore accepted");
                            require(c.busy()&&r.busy()&&c.sequence()==previous&&c.pixels()==published,"invalid restore mutation");
                            if(tick%7==0&&scene!=31){
                                require(c.restore_checkpoint(previous,state)&&r.restore_checkpoint(previous,state),"partial replacement");parity(c,r);++aborted;break;
                            }
                        }
                    }else{require(c.sequence()==previous+1,"sequence");parity(c,r);++completed;}
                }
                require(!c.slice()&&!r.slice(),"idle slice");
            }
        }
        require(c.sequence()==UINT32_MAX&&!c.begin()&&!r.begin()&&!c.advance()&&!r.advance(),"terminal tick");parity(c,r);
        std::cout<<"PASS completed="<<completed<<" replaced_partial="<<aborted<<" slices="<<slices<<" object_bytes="<<sizeof(c)<<'\n';
    }else{
        for(size_t i=0;i<2*ReactionField::lattice_cells;++i)put(state,i,random32(seed)%4097);
        using Clock=std::chrono::steady_clock;std::vector<double> ratios;
        uint64_t sink=0;
        for(unsigned trial=0;trial<19;++trial){
            require(c.restore_checkpoint(0,state)&&r.restore_checkpoint(0,state),"bench reset");
            auto run=[&](auto& field){auto start=Clock::now();for(unsigned i=0;i<512;++i)require(field.advance(),"bench advance");auto end=Clock::now();sink+=field.pixels()[trial%768];return std::chrono::duration<double,std::milli>(end-start).count();};
            double ct,rt;if(trial%2){ct=run(c);rt=run(r);}else{rt=run(r);ct=run(c);}parity(c,r);
            if(trial>=2){ratios.push_back(ct/rt);std::cout<<trial<<","<<ct<<","<<rt<<","<<ct/rt<<'\n';}
        }
        std::sort(ratios.begin(),ratios.end());std::cout<<"median_ratio="<<ratios[ratios.size()/2]<<" min="<<ratios.front()<<" max="<<ratios.back()<<" sink="<<sink<<'\n';
    }
}
