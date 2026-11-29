#pragma once
#include "dma_session.hpp"
namespace cyd_dma {
// Single control/PCM producer. Observations are actual validated contact edges,
// not synthesized release on failed acquisition. Never grants electrical permission.
class FreshIntent {
public:
    enum class Input { invalid, released, musical_down, other_down, held };
private:
    unsigned generation_=0;
    bool tracking_=false, released_=false, authorized_=false;
    bool sync(const Session& s){
        auto stamp=s.ready_stamp();
        if(!stamp){reset();return false;}
        auto token=stamp>>3;
        if(!tracking_||token!=generation_){reset();tracking_=true;generation_=token;}
        return true;
    }
public:
    void reset(){tracking_=released_=authorized_=false;}
    // The caller attaches the stamp sampled before acquisition to the event.
    // Never restamp queued edges. Invalid/stale observations revoke intent.
    void observe(const Session& s,Input input,unsigned capture_stamp){
        if(!sync(s))return;
        if(!capture_stamp||capture_stamp!=((generation_<<3)|1u)){
            released_=authorized_=false;return;
        }
        switch(input){
        case Input::invalid: case Input::other_down: released_=authorized_=false;break;
        case Input::released: released_=true;authorized_=false;break;
        case Input::musical_down: authorized_=released_;released_=false;break;
        case Input::held: released_=false;break;
        }
    }
    bool can_stage(const Session& s){return sync(s)&&authorized_;}
    bool arm(Session& s,unsigned token,bool permit){
        if(!sync(s)||!authorized_||token!=generation_||!permit)return false;
        if(!s.arm_generation(token,permit))return false;
        reset();return true;
    }
};
}
