#pragma once
#include "checkpoint_meter_command.hpp"

template<class Check> void checkpoint_meter_command_test(Check check){
    using Gate=cluster::spatial::MeterCommandGate;
    using A=Gate::Action;
    Gate gate;
    check(gate.finish("digital on",10,false,false)==A::normal,"ordinary arm outside meter");
    check(gate.finish("palette 1",9,false,true)==A::reject,"reject command during meter");
    check(gate.finish("digital on",10,false,true)==A::reject,"no delayed arm");
    check(gate.finish("digital mute",12,false,true)==A::mute,"later mute not trapped");
    check(!gate.take_notice(true),"no interleaved rejection notice");
    check(gate.take_notice(false)&&!gate.take_notice(false),"coalesced rejection notice");
    gate.observe(true);gate.observe(false);
    check(gate.finish("digital on",10,false,false)==A::reject,"partial arm crossing meter end rejected");
    check(gate.take_notice(false),"cross-boundary notice");
    gate.observe(true);
    check(gate.finish("digital mute",12,false,false)==A::mute,"partial mute crossing meter end accepted");
    check(!gate.take_notice(false),"mute silent");
    check(gate.finish("digital mute",12,true,true)==A::reject,"overflow cannot impersonate mute");
    check(gate.finish("digital mute!",13,false,true)==A::reject,"exact mute required");
    check(gate.finish("digital mute",12,false,false)==A::mute,"normal mute");
    check(gate.finish("digital on",10,false,false)==A::normal,"fresh arm allowed after meter");
}
