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
        if(!s.primed()){reset();return false;}
        auto token=s.generation();
        if(!tracking_||token!=generation_){reset();tracking_=true;generation_=token;}
        return true;
    }
public:
    void reset(){tracking_=released_=authorized_=false;}
    void observe(const Session& s,Input input){
        if(!sync(s))return;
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
