#pragma once
// Software-only owner binding for the existing encrypted-peer radio adapter.
// No radio setup, callback registration, queue ownership or audio driver here.
#include "../../cluster/spectral/morph/performance/cyd/radio_surface.hpp"
#include <cstddef>
#include <cstdint>
namespace cyd::platform {
class RadioSurfaceBinding {
    using RadioSurface=morph::performance::cyd::RadioSurface;
public:
    using Surface=morph::performance::cyd::Surface;
    enum class Work { receive, service };
    struct Counters { uint32_t accepted=0,rejected=0,discarded=0,rx_deferred=0,service_deferred=0,send_refused=0; };
    static constexpr unsigned rx_limit=4;
    explicit RadioSurfaceBinding(uint32_t epoch):app_(epoch){}
    // Called only by the control owner; a lost provision requires explicit re-enable.
    void enable(bool requested,bool provisioned){enabled_=requested&&provisioned;app_.enable(enabled_);}
    bool enabled()const{return enabled_;}
    bool ready(uint32_t now)const{return app_.ready(now);}
    void contact(bool down,unsigned x,unsigned y,uint32_t now){app_.surface.contact(down,x,y,now);}
    void cancel(){app_.surface.cancel();}
    void pcm(int16_t* dst){app_.surface.pcm(dst);}
    auto snapshot()const{return app_.surface.snapshot();}
    auto state()const{return app_.surface.state();}
    uint32_t local_count()const{return app_.surface.spectra();}
    uint32_t remote_count()const{return app_.surface.remote_spectra();}
    const Counters& counters()const{return counts_;}
    // Frame is the existing {uint16_t size; uint8_t bytes[Reply{}.size()];}.
    // pop: already peer-filtered, encrypted-provision queue, zero wait; send:
    // existing serialized nonblocking enqueue. No authentication inferred here.
    // admit: scheduler's current budget decision before each bounded unit;
    // this adapter does not assert any hardware timing bound.
    template<class Frame,class Clock,class Pop,class Send,class Admit>
    void service(bool provisioned,Clock&& clock,Pop&& pop,Send&& send,Admit&& admit){
        if(!provisioned&&enabled_)enable(false,false);
        for(unsigned i=0;i<rx_limit;++i){
            if(!admit(Work::receive)){++counts_.rx_deferred;break;}
            Frame f{};
            if(!pop(f))break;
            if(!enabled_){++counts_.discarded;continue;}
            if(f.size>sizeof(f.bytes)||!app_.receive(f.bytes,f.size,clock()))++counts_.rejected;
            else ++counts_.accepted;
        }
        if(!admit(Work::service)){++counts_.service_deferred;return;}
        app_.service(clock(),[&](const auto& packet){
            if(!enabled_||!provisioned||!send(packet)){++counts_.send_refused;return false;}
            return true;
        });
    }
private:
    RadioSurface app_;
    bool enabled_=false;
    Counters counts_{};
};
}
