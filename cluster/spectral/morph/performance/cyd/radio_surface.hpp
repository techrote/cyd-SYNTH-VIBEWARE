#pragma once
// Owner-local consumer prototype. All entrypoints belong to one control owner;
// transport must authenticate peer and enqueue without blocking. PCM never sends.
#include "panel.hpp"
#include "../../radio/session.hpp"
namespace morph::performance::cyd {
class RadioSurface {
public:
    explicit RadioSurface(uint32_t epoch):surface(epoch),lease(epoch){}
    Surface surface;
    void enable(bool on){lease.enable(on);if(!on)surface.remote(false);}
    bool ready(uint32_t now)const{return lease.ready(now);}
    template<class Send> void service(uint32_t now,Send&& send){
        lease.poll(now,surface.state()==State::idle,send);
        surface.remote(lease.ready(now));
        surface.service(now,send);
    }
    bool receive(const uint8_t* p,std::size_t n,uint32_t now){
        if(n==radio::Hello{}.size())return lease.receive(p,n,now);
        if(!p||n!=Reply{}.size()||!lease.ready(now))return false;
        Reply r{};std::copy_n(p,n,r.begin());return surface.receive(r,now);
    }
private:
    radio::MasterLease lease;
};
}
