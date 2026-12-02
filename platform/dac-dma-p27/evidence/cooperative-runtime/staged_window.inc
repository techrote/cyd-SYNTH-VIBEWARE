// Included after the exact cumulative main.cpp hooks. Link-only, no app_main
// change, no board pins, hardware setup, permission, or autonomous worker.
#include "running_window.hpp"
namespace cyd_dma::experimental {
struct TouchObservation { bool down=false; int x=0,y=0; };
struct WindowIo {
    void* context;
    std::uint64_t (*clock_us)(void*); // monotonic, relative to worker start
    bool (*acquire)(void*,std::uint64_t,TouchObservation&); // false is acquisition loss
    bool (*transfer)(void*,unsigned,unsigned,const std::uint16_t*); // synchronous completion
    bool (*external_armed)(void*); // independent observation, not Session::is_running
    IsolationCheck isolated;
    bool valid()const{return clock_us&&acquire&&transfer&&external_armed&&isolated;}
};
class StagedWindow {
    const WindowIo io_;
    RunningWindow window_;
    std::array<std::uint16_t,grimoire::width*Cooperative::rows> strip_{};
    static_assert(grimoire::height==Cooperative::height&&Session::depth==Cooperative::depth);
    struct Adapter {
        StagedWindow& owner;
        const WindowIo& io;
        bool running(){return session.is_running();}
        bool failed(){return session.failed();}
        unsigned generation(){return session.generation();}
        unsigned queued(){return session.queued();}
        std::uint64_t now_us(){return io.clock_us(io.context);}
        bool produce(){return cyd_dma_stage_block();}
        bool touch(std::uint64_t deadline){
            const unsigned gen=generation();const auto start=now_us();
            TouchObservation observed{};
            if(start>=deadline||!io.acquire(io.context,deadline,observed))return false;
            const auto end=now_us();
            if(end<start||end>=deadline||!running()||generation()!=gen)return false;
            if(observed.down&&(observed.x<0||observed.x>=grimoire::width||observed.y<0||observed.y>=grimoire::height))return false;
            // The existing panic zone is terminal. Do not dispatch it before
            // the independent isolation check; denied isolation is a fault.
            if(observed.down&&observed.x>=256&&observed.y<32&&!io.isolated()){session.panic();return false;}
            return cyd_dma_stage_touch(observed.down,observed.x,observed.y,io.isolated);
        }
        bool raster(unsigned y,unsigned n){return cyd_dma_stage_rows(int(y),int(n),owner.strip_.data());}
        bool transfer(unsigned y,unsigned n){return io.transfer(io.context,y,n,owner.strip_.data());}
        bool cancel(){
            // A fault with no queued samples would otherwise skip the staged
            // mute predicate. Still request the independent isolation check.
            if(session.failed()&&!session.queued())(void)io.isolated();
            return cyd_dma_stage_intent(FreshIntent::Input::invalid,0,io.isolated);
        }
        bool poll_lease(bool healthy){return cyd_dma_stage_lease_poll(std::uint32_t(now_us()/1000),io.external_armed(io.context),healthy);}
    };
public:
    StagedWindow(WindowIo io,Cooperative::Budget budget,unsigned period,unsigned gap):io_(io),window_(budget,period,gap){}
    StagedWindow(const StagedWindow&)=delete;
    StagedWindow& operator=(const StagedWindow&)=delete;
    RunningWindow::Outcome step(std::uint64_t armed_since){
        // An incomplete binding must never emit a renewal. The independent
        // watchdog remains responsible for isolation if this binding is absent.
        if(!io_.valid())return {RunningWindow::Result::fault,false};
        Adapter a{*this,io_};return window_.step(a,armed_since);
    }
    const RunningWindow& state()const{return window_;}
};
}
// Retain this exact adapter in a subsequent independently admitted target link.
// Construction and ownership remain within a later explicit control-task binding.
extern "C" unsigned cyd_dma_cooperative_step(cyd_dma::experimental::StagedWindow* window,std::uint64_t armed_since,bool* renew){
    if(renew)*renew=false;
    if(!window||!renew)return unsigned(cyd_dma::experimental::RunningWindow::Result::fault);
    const auto result=window->step(armed_since);*renew=result.renew;return unsigned(result.result);
}
