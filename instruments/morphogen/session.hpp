#pragma once
#include "core.hpp"
#include <atomic>
namespace morphogen {
// One UI producer, one audio consumer. Audio never waits for the display.
class Session {
 struct Event {int x=0,y=0;bool valid=false,down=false;};
 struct Slot {std::atomic<unsigned> owner{0};Snapshot value{};uint32_t serial=0;};
 Engine engine_;
 std::array<Event,64> events_{};
 std::atomic<unsigned> write_{0},read_{0};
 std::atomic<bool> kill_{false};
 std::array<Slot,3> slots_{};
 uint32_t serial_=0;unsigned nextSlot_=0;
public:
 Session()=default;Session(const Session&)=delete;Session& operator=(const Session&)=delete;
 bool touch(bool valid,bool down,int x,int y){
  const unsigned w=write_.load(std::memory_order_relaxed),r=read_.load(std::memory_order_acquire);
  if(w-r>=events_.size()){kill_.store(true,std::memory_order_release);return false;}
  events_[w%events_.size()]={x,y,valid,down};write_.store(w+1,std::memory_order_release);return true;
 }
 void panic(){kill_.store(true,std::memory_order_release);}
 void audio(int16_t* out,size_t frames){
  if(kill_.exchange(false,std::memory_order_acq_rel)){engine_.panic();read_.store(write_.load(std::memory_order_acquire),std::memory_order_release);}
  for(unsigned count=0;count<events_.size();++count){
   const unsigned r=read_.load(std::memory_order_relaxed),w=write_.load(std::memory_order_acquire);if(r==w)break;
   const auto event=events_[r%events_.size()];read_.store(r+1,std::memory_order_release);engine_.touch(event.valid,event.down,event.x,event.y);
  }
  engine_.render(out,frames);
  // FREE=0, READY=1, reader=2, writer=3. Either side owns a slot exclusively.
  for(unsigned i=0;i<slots_.size();++i){
   auto& slot=slots_[(nextSlot_+i)%slots_.size()];unsigned expected=slot.owner.load(std::memory_order_relaxed);
   if(expected>1||!slot.owner.compare_exchange_strong(expected,3,std::memory_order_acquire))continue;
   slot.value=engine_.snapshot();slot.serial=++serial_;slot.owner.store(1,std::memory_order_release);nextSlot_=(nextSlot_+i+1)%slots_.size();break;
  }
 }
 bool snapshot(Snapshot& result,uint32_t& last){
  bool changed=false;
  for(auto& slot:slots_){
   unsigned expected=1;if(!slot.owner.compare_exchange_strong(expected,2,std::memory_order_acquire))continue;
   if(int32_t(slot.serial-last)>0){result=slot.value;last=slot.serial;changed=true;}
   slot.owner.store(0,std::memory_order_release);
  }
  return changed;
 }
};
static_assert(std::atomic<unsigned>::is_always_lock_free,"Audio exchange needs lock-free 32-bit atomics");
}
