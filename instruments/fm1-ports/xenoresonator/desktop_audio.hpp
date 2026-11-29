#pragma once
#include "exchange.hpp"
namespace portx {
enum class DesktopResult { idle, queued, drained, failed };
// Audio-thread-only queue owner. Panic epochs are independent of the final
// gesture state: a rapid restart cannot conceal a pending device reset.
class DesktopAudio {
  uint32_t cursor_=0, alarm_=0, reset_epoch_=0;
  bool failed_=false;
  template<class Backend> DesktopResult sync(Exchange& bus, Backend& backend){
    if(failed_)return DesktopResult::failed;
    const auto epoch=bus.panic.load(std::memory_order_acquire);
    if(epoch==reset_epoch_)return DesktopResult::idle;
    if(!backend.reset()){failed_=true;return DesktopResult::failed;}
    reset_epoch_=epoch;
    return DesktopResult::drained;
  }
public:
  template<class Backend> DesktopResult step(Exchange& bus,Engine& engine,int16_t (&pcm)[3][128],Backend& backend,unsigned prepared=3){
    auto result=sync(bus,backend);
    if(result!=DesktopResult::idle)return result;
    bool queued=false;
    for(unsigned i=0;i<prepared;++i){
      if(!backend.available(i))continue;
      result=sync(bus,backend);if(result!=DesktopResult::idle)return result;
      bus.pump(engine,cursor_,alarm_);
      engine.render(pcm[i],128);bus.publish(engine.view());
      result=sync(bus,backend);if(result!=DesktopResult::idle)return result;
      if(!backend.write(i)){failed_=true;return DesktopResult::failed;}
      queued=true;
      result=sync(bus,backend);if(result!=DesktopResult::idle)return result;
    }
    return queued?DesktopResult::queued:DesktopResult::idle;
  }
};
}
