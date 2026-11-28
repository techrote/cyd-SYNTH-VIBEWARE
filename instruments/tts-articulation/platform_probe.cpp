#include "vocalis/core.hpp"
#include <clock_sink.hpp>
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>

int main(){
    vocalis::Engine engine;vocalis::Control c{};
    c.panic=false;c.autoplay=true;c.gate=true;
    auto phrase=ttsart::parse_text("platform clock");
    cyd_platform::ClockSink sink;
    std::array<std::int16_t,ttsart::kBlock> pcm{};
    for(unsigned b=0;b<2;++b){engine.render(c,phrase,pcm.data(),pcm.size());assert(sink.push(pcm.data()));}
    assert(sink.queued()==2*ttsart::kBlock);assert(sink.start());
    unsigned nonmid=0;for(unsigned i=0;i<2*ttsart::kBlock;++i)if(sink.tick()!=cyd_platform::ClockSink::midpoint)++nonmid;
    assert(nonmid>0);
    sink.invalidate();assert(!sink.acknowledged());assert(sink.tick()==cyd_platform::ClockSink::midpoint);assert(sink.acknowledged());
    std::cout<<"TTS PLATFORM clock-sink compatibility PASS nonmid="<<nonmid<<"\n";
}
