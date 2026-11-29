#include "idf_bridge.hpp"
#include "lease_monitor.hpp"
#include "panel.hpp"
static cyd_dma::Session session;
static cyd_dma::IdfBridge bridge(session);
static grimoire::Engine engine;
static grimoire::Touch touch(engine);
static grimoire::PanelRaster raster;
// Retained for exact target link review; not called by app_main. No board
// isolation implementation, gate release, SPI initialization or flash path.
extern "C" bool cyd_dma_worker_start(cyd_dma::IsolationCheck check){return bridge.start(check);}
extern "C" bool cyd_dma_worker_stop(cyd_dma::IsolationCheck check){return bridge.stop(check);}
extern "C" bool cyd_dma_stage_block(){
    if(session.failed()||session.queued()>=cyd_dma::Session::depth)return false;
    std::array<std::int16_t,cyd_dma::Session::frames> pcm{};
    engine.process(pcm.data(),pcm.size());return session.push(pcm.data());
}
extern "C" void cyd_dma_stage_touch(bool down,int x,int y){
    if(!down)touch.up();else if(touch.contact())touch.move(x,y);else touch.down(x,y);
    if(engine.snapshot().muted)session.panic();
}
extern "C" bool cyd_dma_stage_rows(int first,int count,std::uint16_t* dst){
    if(first==0)raster.begin(grimoire::capture_panel(engine,touch));
    return raster.render(first,count,dst);
}
extern "C" void app_main(){} // explicitly no activation
