#pragma once
#include "dma_session.hpp"
namespace cyd_dma {
// Software supervisor only. A returned renewal must be consumed by a separate
// fail-muted physical watchdog with its own clock and power-loss behavior.
// No same-MCU timer or boolean is accepted as proof of electrical isolation.
class LeaseMonitor {
    Session& session_;
    std::uint32_t start_,last_;
    unsigned progress_=0, run_progress_=0;
    bool seen_=false;
public:
    static constexpr std::uint32_t startup_ms=250, gap_ms=20;
    LeaseMonitor(Session& s,std::uint32_t now):session_(s),start_(now),last_(now),progress_(s.progress()),run_progress_(s.running_progress()),seen_(progress_!=0){}
    bool poll(std::uint32_t now,bool armed,bool producer_healthy){
        if(session_.failed()||!producer_healthy||armed!=session_.is_running()){session_.panic();return false;}
        const auto p=session_.progress();
        const bool fresh=p!=progress_;
        // Test the OLD observation deadline before accepting new progress.
        // A late supervisor poll must not renew after a watchdog lease gap,
        // even if many DMA EOFs occurred while the supervisor was stalled.
        if(((session_.starting()||!seen_)&&std::uint32_t(now-start_)>=startup_ms)||
           ((seen_||armed||session_.primed())&&std::uint32_t(now-last_)>=gap_ms)){
            session_.panic();return false;
        }
        if(fresh){progress_=p;last_=now;seen_=true;}
        // Armed is a supervisor-owned assertion after physical preflight and
        // Session::arm success; repeated polling cannot renew a stale lease.
        auto rp=session_.running_progress();
        const bool run_fresh=rp!=run_progress_;
        run_progress_=rp;
        return armed&&fresh&&run_fresh&&session_.fresh_run()&&session_.is_running()&&!session_.failed();
    }
};
}
