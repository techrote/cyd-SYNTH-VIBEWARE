#include "reaction_view.hpp"
#include <iostream>
#include <cstdlib>
namespace sf=cluster::spatial;
namespace cp=sf::checkpoint;
static void require(bool ok,const char* why){if(!ok){std::cerr<<"FAIL "<<why<<'\n';std::exit(1);}}
static bool snap(sf::ReactionView& v,const sf::ReactionField& f,uint32_t t){auto p=sf::encode(91,f);return v.receive(p.data(),p.size(),t);}
static void seed(sf::ReactionView& v,sf::ReactionField& f,uint32_t t){
    v.present(t);v.allow_remote(true);
    for(unsigned i=0;i<15;++i)require(f.advance(),"seed worker");
    require(snap(v,f,t),"first snapshot");
    sf::ReactionField::Checkpoint state{};require(f.export_checkpoint(state),"export");
    for(std::size_t i=0;i<cp::parts;++i){auto p=cp::encode(91,15,state,i);require(v.receive(p.data(),p.size(),t),"checkpoint");}
    v.step(t);v.present(t);require(v.follower().admitted==1&&v.follower().remote(),"admitted");
    for(unsigned i=16;i<=25;++i){require(f.advance(),"advance");require(snap(v,f,t+50u*(i-15)),"snapshot");v.step(t+50u*(i-15));v.present(t+50u*(i-15));}
}
static void run(uint32_t base){
    sf::ReactionView v(91);sf::ReactionField worker;seed(v,worker,base);
    const uint32_t start=base+501u;
    v.allow_remote(false);v.present(start); // direct UI call even before next poll
    require(v.image()==v.follower().local().pixels(),"manual immediate");
    for(unsigned i=0;i<25;++i){v.step(start+i*2);v.present(start+i*2);}
    require(v.follower().local().sequence()==16,"first local tick");
    v.allow_remote(true);v.present(start+50);require(!snap(v,worker,start+50),"stale rejected");
    unsigned hidden=0,polls=0,publications=0;auto prior=v.follower().local().sequence();
    uint32_t now=start+50;
    for(unsigned i=0;i<225;++i){now=start+50+i*2;auto slices=v.follower().slices;v.step(now);v.present(now);
        require(v.follower().slices-slices<=1,"slice bound");
        if(v.frozen())++polls;
        if(v.follower().local().sequence()!=prior){++publications;prior=v.follower().local().sequence();if(v.image()!=v.follower().local().pixels())++hidden;}
    }
    std::cout<<"manual base="<<base<<" frozen_polls="<<polls<<" hidden_publications="<<hidden<<" publications="<<publications<<" native_view_bytes="<<sizeof(v)<<'\n';
    require(polls==0&&hidden==0&&publications>=8,"local-resume visibility");
    require(v.follower().caught_up==1&&v.follower().local().sequence()==25,"completed exact catchup");
    sf::ReactionField::Checkpoint a{},b{};require(worker.export_checkpoint(a)&&v.follower().local().export_checkpoint(b)&&a==b,"state parity");
    // Fresh packet accepted but disconnected before control tick: no premature latch reset.
    require(worker.advance()&&snap(v,worker,now+1),"new snapshot");v.transport_lost();v.step(now+1);v.present(now+1);require(!v.frozen()&&v.image()==v.follower().local().pixels(),"lost before consume");
    require(!snap(v,worker,now+2),"lost snapshot cannot resurrect");
    require(worker.advance()&&snap(v,worker,now+3),"fresh rejoin");v.step(now+3);v.present(now+3);require(v.follower().remote()&&v.blending(),"fresh blend");
    // Supply fresh checkpoint on new remote session; autonomous loss must still freeze.
    require(worker.export_checkpoint(a),"fresh export");for(std::size_t i=0;i<cp::parts;++i){auto p=cp::encode(91,worker.sequence(),a,i);require(v.receive(p.data(),p.size(),now+3),"fresh checkpoint");}v.step(now+3);
    require(v.follower().admitted==2,"fresh checkpoint admitted");
    for(unsigned i=0;i<3;++i){require(worker.advance(),"remote advance");require(snap(v,worker,now+53+i*50),"remote next");v.step(now+53+i*50);v.present(now+53+i*50);}
    auto last=v.image();v.transport_lost();v.step(now+154);v.present(now+154);require(v.frozen()&&v.image()==last,"autonomous freeze");
    unsigned n=0;while(v.frozen()&&n++<100){v.step(now+154);v.present(now+154);if(v.frozen())require(v.image()==last,"autonomous partial leak");}
    require(!v.frozen()&&v.follower().local().sequence()==worker.sequence(),"autonomous catchup");
    require(worker.export_checkpoint(a)&&v.follower().local().export_checkpoint(b)&&a==b,"autonomous parity");
    // Rapid local -> remote toggle with no step must not expose cached remote.
    require(worker.advance()&&snap(v,worker,now+155),"remote toggle setup");v.step(now+155);v.present(now+155);
    v.allow_remote(false);v.allow_remote(true);v.present(now+155);require(v.image()==v.follower().local().pixels(),"rapid toggle cached remote");
    v.step(now+155);v.present(now+155);require(!v.frozen()&&!v.follower().remote(),"rapid toggle remains local");
    std::cout<<"PASS manual fallback, stale rejection, fresh rejoin, autonomous freeze/parity, rapid toggle\n";
}
int main(){run(1000);run(0xffffff00u);}
