#pragma once
// HYBRID091: cooperative single-owner gesture-to-spectral-audio consumer.
// All methods run on the same owner; no ISR, cross-task or hardware audio contract implied.
#include "../voice/voice.hpp"
namespace morph::performance {
struct Controls { unsigned x=0,y=0,pitch=94,level=192; };
struct Panel {
    explicit Panel(uint32_t epoch): scheduler(epoch) {}
    bool touch(Controls c) {
        if(c.x>255||c.y>255||c.pitch<45||c.pitch>180||c.level>256)return false;
        if(!held||c.x!=controls.x||c.y!=controls.y)dirty=true;
        if(!held||c.level!=controls.level)level_dirty=true;
        controls=c;held=true;return true;
    }
    void release(){if(!held)return;held=false;dirty=false;valid_spectrum=false;pending_mute=true;eligible=false;}
    void remote(bool on){offload=on;if(!on)lost();}
    void lost(){if(scheduler.state==State::waiting)scheduler.state=State::local;}
    bool receive(const Reply& r,uint32_t now){return scheduler.accept(r,now);}
    template<class Send> void tick(uint32_t now,Send&& send){
        scheduler.step(now);
        const bool was_ready=scheduler.state==State::ready;
        Reply r{};
        if(scheduler.take(r,now)){
            if(held&&eligible){spectrum=r;valid_spectrum=true;level_dirty=true;if(scheduler.remote)++remote_count;else ++local_count;}
            else ++discarded;
        }else if(scheduler.clear_expired()||was_ready){
            ++expired;if(held)dirty=true;
        }
        if(!held)eligible=false;
        if(held&&dirty&&scheduler.state==State::idle&&seq!=UINT32_MAX){
            Request q{};head(q.data(),1,scheduler.epoch,++seq,20);
            for(unsigned i=0;i<4;++i){q[16+i]=uint8_t(controls.x*(i+1));q[20+4*i]=uint8_t(1+i*5+controls.x/16);q[21+4*i]=uint8_t(1+i*2+controls.y/64);q[22+4*i]=uint8_t(controls.y*64/255);q[23+4*i]=uint8_t(255-i*36);}
            if(scheduler.begin(q,now,offload)){dirty=false;eligible=true;if(offload&&!send(q))lost();}
        }
    }
    void render(int16_t* dst,std::size_t n){
        // Mute takes priority over old results, including release/repress between blocks.
        if(pending_mute){voice.mute();pending_mute=false;}
        if(held&&valid_spectrum&&level_dirty){voice.spectrum(spectrum,controls.level);level_dirty=false;}
        voice.pitch(controls.pitch);voice.render(dst,n);
    }
    uint32_t remote_count=0,local_count=0,discarded=0,expired=0;
    bool sounding()const{return held&&valid_spectrum;}
    State state()const{return scheduler.state;}
private:
    Scheduler scheduler;
    voice::Voice voice;
    Controls controls{};Reply spectrum{};
    uint32_t seq=0;
    bool held=false,dirty=false,level_dirty=false,valid_spectrum=false,pending_mute=false,eligible=false,offload=false;
};
}
