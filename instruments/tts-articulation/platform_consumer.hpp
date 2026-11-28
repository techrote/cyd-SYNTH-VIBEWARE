#pragma once
#include "common/speech.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace ttsart {

// Instrument-side producer for the shared PLATFORM ClockSink contract.
// This class owns no timer, DAC, I2S, DMA, display or touch peripheral.
// Exactly one serialized control/render owner may call it.
template<class Sink>
class ClockedBlockProducer {
    static_assert(Sink::block==kBlock,"TTS block size must match reviewed PLATFORM geometry");
    static_assert(Sink::prime==2*kBlock,"TTS priming must match reviewed PLATFORM geometry");
    Sink& sink_;
    std::array<std::int16_t,kBlock> pcm_{};
    bool armed_=false;
    bool started_=false;

    void fail_closed() {
        armed_=false;started_=false;sink_.invalidate();
    }
public:
    explicit ClockedBlockProducer(Sink& sink):sink_(sink) {
        sink_.invalidate();
    }
    ClockedBlockProducer(const ClockedBlockProducer&)=delete;
    ClockedBlockProducer& operator=(const ClockedBlockProducer&)=delete;

    bool armed() const { return armed_; }
    bool started() const { return started_; }

    bool arm() {
        if(armed_||sink_.faulted()||!sink_.acknowledged())return false;
        armed_=true;started_=false;return true;
    }

    void invalidate() {
        fail_closed();
    }

    void service() {
        if(sink_.faulted())fail_closed();
    }

    template<class Render>
    bool fill(Render&& render) {
        service();
        if(!armed_||!sink_.acknowledged()||sink_.faulted()||sink_.queued()>Sink::prime)return false;
        std::forward<Render>(render)(pcm_.data(),pcm_.size());
        if(!sink_.push(pcm_.data())){fail_closed();return false;}
        if(!started_&&sink_.queued()>=Sink::prime) {
            if(!sink_.start()){fail_closed();return false;}
            started_=true;
        }
        if(sink_.faulted()){fail_closed();return false;}
        return true;
    }
};

} // namespace ttsart
