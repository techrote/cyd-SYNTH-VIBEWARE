#include "shutdown_supervisor.hpp"
#include "lease_monitor.hpp"
#include "fresh_intent.hpp"
#include "panel.hpp"
#if defined(ESP_PLATFORM)
static DRAM_ATTR cyd_dma::Session session;
#else
static cyd_dma::Session session;
#endif
static cyd_dma::IdfBridge bridge(session);
// Provisional software disposition budget, not an electrical safety limit.
static cyd_dma::ShutdownSupervisor shutdown(session,20);
static grimoire::Engine engine;
static grimoire::Touch touch(engine);
static grimoire::PanelRaster raster;
static cyd_dma::FreshIntent intent;
static cyd_dma::LeaseMonitor lease(session,0);
// Retained for exact target link review; not called by app_main. No board
// isolation implementation, gate release, SPI initialization or flash path.
extern "C" bool cyd_dma_worker_start(cyd_dma::IsolationCheck check){return bridge.start(check);}
// Request/poll belong to the supervisor; only the SDK worker may call stop.
extern "C" bool cyd_dma_shutdown_request(unsigned now){return shutdown.request(now);}
extern "C" unsigned cyd_dma_shutdown_poll(unsigned now){return unsigned(shutdown.poll(now));}
extern "C" bool cyd_dma_worker_stop(cyd_dma::IsolationCheck check,unsigned (*now)()){
    if(!now)return false; // supervisor must poll/expire the pending request
    return shutdown.run(bridge,check,now);
}
extern "C" bool cyd_dma_stage_block(){
    if(session.failed()||session.queued()>=cyd_dma::Session::depth||
       (!session.is_running()&&!intent.can_stage(session)))return false;
    std::array<std::int16_t,cyd_dma::Session::frames> pcm{};
    engine.process(pcm.data(),pcm.size());return session.push(pcm.data());
}
// Validated contact observations only; never translate acquisition failure to
// release. Caller must independently isolate before a flush-class command.
// An ordinary musical cancellation is not a terminal driver panic.
extern "C" bool cyd_dma_stage_touch(bool down,int x,int y,cyd_dma::IsolationCheck isolated){
    if(session.failed())return false;
    if(down&&(x<0||x>=grimoire::width||y<0||y>=grimoire::height||
              (x>=256&&y<32))){
        touch.cancel();intent.reset();session.panic();return false;
    }
    if(!down){touch.up();return true;}
    const bool flush=touch.contact()?touch.move(x,y):touch.down(x,y);
    if(!flush)return !session.failed();
    intent.reset();
    return session.request_mute(isolated&&isolated());
}
extern "C" bool cyd_dma_stage_rows(int first,int count,std::uint16_t* dst){
    if(first==0)raster.begin(grimoire::capture_panel(engine,touch));
    return raster.render(first,count,dst);
}
// Link-only hooks: caller supplies independently verified isolation/permission,
// validated contact edges and monotonic milliseconds relative to worker start.
// No GPIO gate or production touch adapter; never call from app_main.
extern "C" bool cyd_dma_stage_mute(cyd_dma::IsolationCheck isolated){
    intent.reset();return session.request_mute(isolated&&isolated());
}
// Capture before the acquisition starts; retain unchanged through delivery.
extern "C" unsigned cyd_dma_stage_capture(){return session.ready_stamp();}
extern "C" bool cyd_dma_stage_intent(cyd_dma::FreshIntent::Input input,unsigned capture_stamp,cyd_dma::IsolationCheck isolated){
    // Loss of a valid acquisition is cancellation, never a release edge.
    // Revoke active/queued audio only after the caller confirms isolation.
    if(input==cyd_dma::FreshIntent::Input::invalid){
        const bool accepted=(session.is_running()||session.queued())
            ?cyd_dma_stage_mute(isolated):!session.failed();
        touch.cancel();intent.reset();return accepted;
    }
    intent.observe(session,input,capture_stamp);
    // Ready-phase PCM prepared for abandoned intent cannot become the next
    // gesture's PCM. Start a new isolated generation, not a queue reuse.
    if(session.primed()&&session.queued()&&!intent.can_stage(session)){
        return cyd_dma_stage_mute(isolated);
    }
    return !session.failed();
}
extern "C" bool cyd_dma_stage_rearm(unsigned token,cyd_dma::IsolationCheck permit){
    return intent.arm(session,token,permit&&permit());
}
extern "C" bool cyd_dma_stage_lease_poll(unsigned elapsed_ms,bool armed,bool healthy){
    return lease.poll(elapsed_ms,armed,healthy);
}
extern "C" void app_main(){} // explicitly no activation
