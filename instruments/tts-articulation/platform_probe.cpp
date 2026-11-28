#include "vocalis/core.hpp"
#include "phonogrid/core.hpp"
#include "platform_consumer.hpp"
#include <clock_sink.hpp>
#include <array>
#include <cassert>
#include <cstdint>
#include <iostream>

int main(){
    cyd_platform::ClockSink sink;
    ttsart::ClockedBlockProducer<cyd_platform::ClockSink> producer(sink);

    assert(!producer.arm());
    assert(!sink.acknowledged());
    assert(sink.tick()==cyd_platform::ClockSink::midpoint);
    assert(sink.acknowledged());
    assert(producer.arm());

    vocalis::Engine vocal;
    vocalis::Control vc{};
    vc.panic=false;vc.autoplay=true;vc.gate=true;
    const auto phrase=ttsart::parse_text("platform clock");
    assert(producer.fill([&](std::int16_t* pcm,std::size_t n){vocal.render(vc,phrase,pcm,n);}));
    assert(producer.fill([&](std::int16_t* pcm,std::size_t n){vocal.render(vc,phrase,pcm,n);}));
    assert(producer.started());
    assert(sink.queued()==2*ttsart::kBlock);

    unsigned nonmid=0;
    for(unsigned i=0;i<2*ttsart::kBlock;++i)
        if(sink.tick()!=cyd_platform::ClockSink::midpoint)++nonmid;
    assert(nonmid>0);

    // Starvation is fail-closed and cannot silently resume.
    assert(sink.tick()==cyd_platform::ClockSink::midpoint);
    assert(sink.faulted());
    producer.service();
    assert(!producer.armed());
    assert(!sink.acknowledged());
    assert(sink.tick()==cyd_platform::ClockSink::midpoint);
    assert(sink.acknowledged()&&!sink.faulted());

    // Panic/cancel invalidation discards every queued pre-invalidation code.
    vocal.reset();
    assert(producer.arm());
    assert(producer.fill([&](std::int16_t* pcm,std::size_t n){vocal.render(vc,phrase,pcm,n);}));
    assert(producer.fill([&](std::int16_t* pcm,std::size_t n){vocal.render(vc,phrase,pcm,n);}));
    for(unsigned i=0;i<17;++i)(void)sink.tick();
    producer.invalidate();
    assert(!sink.acknowledged());
    assert(sink.tick()==cyd_platform::ClockSink::midpoint);
    assert(sink.acknowledged()&&sink.queued()==0);

    // The same producer contract serves PHONOGRID without peripheral ownership.
    phonogrid::Engine grid_engine;
    phonogrid::Control gc{};
    gc.panic=false;gc.play=true;gc.loop=true;
    const auto parsed=ttsart::parse_phonetic_detailed("AA EE SS KK RR",false);
    auto grid=phonogrid::factory_grid();
    phonogrid::import_phrase(grid,parsed);
    assert(producer.arm());
    assert(producer.fill([&](std::int16_t* pcm,std::size_t n){grid_engine.render(gc,grid,pcm,n);}));
    assert(producer.fill([&](std::int16_t* pcm,std::size_t n){grid_engine.render(gc,grid,pcm,n);}));
    unsigned grid_nonmid=0;
    for(unsigned i=0;i<2*ttsart::kBlock;++i)
        if(sink.tick()!=cyd_platform::ClockSink::midpoint)++grid_nonmid;
    assert(grid_nonmid>0);
    producer.invalidate();
    assert(sink.tick()==cyd_platform::ClockSink::midpoint);

    std::cout<<"TTS PLATFORM ClockSink consumer PASS vocal_nonmid="<<nonmid
             <<" grid_nonmid="<<grid_nonmid<<"\n";
}
