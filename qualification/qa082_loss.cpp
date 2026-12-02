// Independent QA082 witness. Compile with -I<exact cluster source>.
#include "reaction_view.hpp"
#include <cstdlib>
#include <iostream>
namespace sf=cluster::spatial;
namespace cp=sf::checkpoint;
static void require(bool ok,const char* what){if(!ok){std::cerr<<"FAIL "<<what<<'\n';std::exit(1);}}
static void loss(sf::ReactionView& v){
#ifdef QA082_PREDECESSOR
    (void)v;
#else
    v.transport_lost();
#endif
}
static void advance(sf::ReactionField& f,unsigned to){while(f.sequence()<to)require(f.advance(),"advance");}
static bool snapshot(sf::ReactionView& v,sf::ReactionField& f,uint32_t now){auto p=sf::encode(91,f);return v.receive(p.data(),p.size(),now);}
static void checkpoint(sf::ReactionView& v,sf::ReactionField& f,uint32_t now,bool expected){
    sf::ReactionField::Checkpoint s{};require(f.export_checkpoint(s),"export");
    for(std::size_t i=0;i<cp::parts;++i){auto p=cp::encode(91,f.sequence(),s,i);require(v.receive(p.data(),p.size(),now)==expected,"checkpoint acceptance");}
}
static void exact(sf::ReactionView& v,sf::ReactionField& f){sf::ReactionField::Checkpoint a{},b{};require(v.follower().local().export_checkpoint(a)&&f.export_checkpoint(b)&&a==b,"state parity");}
static void pending_complete(uint32_t t){
    sf::ReactionView v(91);sf::ReactionField f;
    v.allow_remote(true);advance(f,5);require(snapshot(v,f,t),"initial snapshot");checkpoint(v,f,t,true);v.step(t);v.present(t);
    require(v.follower().saved_sequence()==5&&v.follower().admitted==1,"saved checkpoint");
    advance(f,7);require(snapshot(v,f,t+100),"latest snapshot");v.step(t+100);v.present(t+100);auto image=v.image();
    sf::ReactionField at7=f;advance(f,8);checkpoint(v,f,t+101,true); // complete but not admitted
    loss(v);v.step(t+101);v.present(t+101);
    require(v.remote_allowed()&&!v.follower().remote()&&v.frozen(),"immediate known loss");
    require(v.follower().saved_sequence()==5&&v.follower().catchup_target()==7,"saved state and target");
    require(!snapshot(v,at7,t+101),"snapshot high water");checkpoint(v,f,t+101,false);
    unsigned n=1;while(v.frozen()&&n<51){require(v.image()==image,"partial image exposure");loss(v);require(v.step(t+101),"catchup progress");v.present(t+101);++n;}
    require(n==50&&!v.frozen()&&v.follower().caught_up==1,"exact bounded catchup");exact(v,at7);
    require(snapshot(v,f,t+102),"fresh snapshot after loss");v.step(t+102);
    require(v.follower().remote()&&v.follower().admitted==1&&v.follower().saved_sequence()==5,"discard complete pending transfer");
    advance(f,9);require(snapshot(v,f,t+103),"next snapshot");checkpoint(v,f,t+103,true);v.step(t+103);
    require(v.follower().admitted==2&&v.follower().saved_sequence()==9,"fresh checkpoint rejoin");exact(v,f);
    v.allow_remote(false);loss(v);v.step(t+104);v.present(t+104);
    require(!v.remote_allowed()&&!v.frozen()&&!v.follower().remote(),"manual local remains disabled");
    advance(f,10);require(!snapshot(v,f,t+105),"manual local traffic refusal");
}
static void cold(uint32_t t){
    sf::ReactionView v(91);sf::ReactionField f;v.allow_remote(true);advance(f,4);require(snapshot(v,f,t),"cold snapshot");v.step(t);
    loss(v);v.step(t+1);require(!v.follower().remote()&&v.follower().cold_losses==1&&!v.frozen(),"cold loss fallback");
    loss(v);v.step(t+2);require(v.follower().cold_losses==1,"duplicate cold loss accounting");
    advance(f,5);require(snapshot(v,f,t+3),"cold rejoin");v.step(t+3);require(v.follower().remote(),"cold rejoin admitted");
}
int main(){for(uint32_t t:{0u,0xffffffb0u,0xfffffffeu}){pending_complete(t);cold(t);}std::cout<<"PASS 6 independent scenarios: complete pending transfer, cold loss, wrap, exact catchup, manual override\n";}
