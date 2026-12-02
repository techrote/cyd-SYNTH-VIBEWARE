#include "main.cpp"
#include <cassert>
#include <iostream>
#include <string>
using namespace cyd_dma::experimental;
using Input=cyd_dma::FreshIntent::Input;
using R=RunningWindow::Result;
static dac_continuous_s handle;
static dac_event_callbacks_t callbacks{};
static void* callback_context=nullptr;
static std::array<std::array<std::uint8_t,256>,4> dma{};
static unsigned sequence=0,nonneutral=0,isolations=0;
static bool armed=false,allow_isolation=true;
static std::uint64_t now=0;
static bool isolate(){++isolations;if(allow_isolation)armed=false;return allow_isolation;}
static bool permit(){return true;}
esp_err_t dac_continuous_new_channels(const dac_continuous_config_t*,dac_continuous_handle_t* out){*out=&handle;return ESP_OK;}
esp_err_t dac_continuous_register_event_callback(dac_continuous_handle_t,const dac_event_callbacks_t* cb,void* ctx){callbacks=*cb;callback_context=ctx;return ESP_OK;}
esp_err_t dac_continuous_enable(dac_continuous_handle_t){return ESP_OK;}
esp_err_t dac_continuous_start_async_writing(dac_continuous_handle_t){return ESP_OK;}
esp_err_t dac_continuous_disable(dac_continuous_handle_t){return ESP_OK;}
esp_err_t dac_continuous_write_asynchronously(dac_continuous_handle_t,std::uint8_t* dst,std::size_t n,const std::uint8_t* src,std::size_t count,std::size_t* loaded){
    assert(n==256&&count==128);for(unsigned i=0;i<count;++i){dst[2*i+1]=src[i];if(src[i]!=128)++nonneutral;}*loaded=count;return ESP_OK;
}
static void eof(){auto& d=dma[sequence++%4];dac_event_data_t e{d.data(),256,256};callbacks.on_convert_done(&handle,&e,callback_context);}
static void advance(std::uint64_t delta){
    const auto end=now+delta;
    while(std::uint64_t(sequence+1)*16000/3<=end){now=std::uint64_t(sequence+1)*16000/3;eof();}
    now=end;
}
static void neutral_ring(){
    for(unsigned i=0;i<8;++i){advance(std::uint64_t(sequence+1)*16000/3-now);assert(!cyd_dma_stage_lease_poll(unsigned(now/1000),false,true));}
    assert(session.primed()&&session.queued()==0&&!session.failed());
    for(auto& d:dma)for(unsigned i=0;i<128;++i)assert(d[2*i+1]==128);
}
static std::uint64_t arm(){
    auto stamp=cyd_dma_stage_capture();assert(stamp);
    assert(cyd_dma_stage_intent(Input::released,stamp,permit));
    assert(cyd_dma_stage_touch(true,120,100,permit));assert(cyd_dma_stage_intent(Input::musical_down,stamp,permit));
    for(unsigned i=0;i<4;++i)assert(cyd_dma_stage_block());
    assert(cyd_dma_stage_rearm(session.generation(),permit));armed=true;return now;
}
struct IoModel {
    bool valid=true,down=true,transfer_ok=true;
    int x=120,y=100;unsigned scan_us=200,scans=0,transfers=0,frames=0,expected_row=0;
    grimoire::PanelRaster reference;
    static std::uint64_t clock(void*){return now;}
    static bool external(void*){return armed;}
    static bool acquire(void* ctx,std::uint64_t,TouchObservation& out){
        auto& a=*static_cast<IoModel*>(ctx);++a.scans;advance(a.scan_us);out={a.down,a.x,a.y};return a.valid;
    }
    static bool transfer(void* ctx,unsigned y,unsigned n,const std::uint16_t* data){
        auto& a=*static_cast<IoModel*>(ctx);assert(n==8&&y==a.expected_row);
        if(y==0)a.reference.begin(grimoire::capture_panel(engine,touch));
        std::array<std::uint16_t,grimoire::width*8> expected{};
        assert(a.reference.render(int(y),int(n),expected.data()));assert(std::equal(expected.begin(),expected.end(),data));
        ++a.transfers;a.expected_row+=n;if(a.expected_row==240){a.expected_row=0;++a.frames;}
        advance(1076);return a.transfer_ok;
    }
    WindowIo binding(){return {this,clock,acquire,transfer,external,isolate};}
};
static RunningWindow::Outcome step(StagedWindow& w,std::uint64_t started){
    bool renew=true;const auto result=cyd_dma_cooperative_step(&w,started,&renew);return {R(result),renew};
}
int main(int argc,char** argv){
    assert(argc==2);const std::string mode=argv[1];app_main();assert(!callbacks.on_convert_done);
    assert(cyd_dma_worker_start(permit));neutral_ring();auto started=arm();
    IoModel io;Cooperative::Budget b{1000,1000,1500,1500,500};
    if(mode=="pressure")b.touch=22000;
    const unsigned gap=mode=="lease"?50000:10000;
    StagedWindow w(io.binding(),b,2000,gap);
    if(mode=="pressure"){
        for(unsigned i=0;i<3;++i){auto o=step(w,started);assert(o.result==R::pressure&&!o.renew);advance(3000);}
        advance(1000);auto o=step(w,started);assert(o.result==R::cancelled&&!o.renew&&io.scans==0&&io.transfers==0);
    }else if(mode=="late"){
        advance(9500);io.scan_us=500;io.down=false;auto o=step(w,started);
        assert(o.result==R::cancelled&&!o.renew&&io.scans==1&&io.transfers==0&&!touch.contact());
    }else if(mode=="lease"){
        // Fresh DMA progress after an old 20ms supervisor gap is not renewal.
        advance(20000);auto o=step(w,started);assert(o.result==R::fault&&!o.renew&&session.failed()&&!touch.contact());
    }else if(mode=="panic"||mode=="panic-denied"){
        io.x=280;io.y=10;allow_isolation=mode=="panic";
        auto o=step(w,started);assert(o.result==R::fault&&!o.renew&&session.failed()&&!touch.contact()&&io.transfers==0);
    }else if(mode=="denied"||mode=="transfer"){
        io.valid=mode!="denied";allow_isolation=mode!="denied";io.transfer_ok=mode!="transfer";
        auto o=step(w,started);assert(o.result==R::fault&&!o.renew&&session.failed()&&!touch.contact());
        unsigned before=isolations;assert(step(w,started).result==R::fault&&isolations==before);
    }else{
        assert(mode=="music"||mode=="flush");unsigned renewals=0;
        for(unsigned i=0;i<91;++i){io.x=120+int(i%40);io.y=90+int(i%20);auto o=step(w,started);assert(o.result==R::progress);renewals+=o.renew;}
        assert(io.frames==3&&io.expected_row==8&&w.state().stats().frames==3&&nonneutral>0&&renewals>0&&touch.contact());
        // External cancellation/rearm without an intervening scheduler call.
        auto old=session.generation();assert(cyd_dma_stage_intent(Input::invalid,0,isolate));neutral_ring();
        assert(!cyd_dma_stage_rearm(old,permit));started=arm();io.expected_row=0;
        assert(step(w,started).result==R::progress&&w.state().next_row()==8&&w.state().previous_stats().frames==3);
        if(mode=="flush"){
            io.down=false;while(touch.contact()){advance(500);assert(step(w,started).result==R::progress);}
            io.down=true;io.x=10;io.y=10;advance(2000);auto o=step(w,started);assert(o.result==R::inactive&&!o.renew&&!session.is_running()&&!session.failed());
        }else{
            io.valid=false;advance(2000);auto o=step(w,started);assert(o.result==R::cancelled&&!o.renew&&!touch.contact());
        }
        std::cout<<"frames="<<io.frames<<" strips="<<io.transfers<<" nonneutral="<<nonneutral<<" renewals="<<renewals<<'\n';
    }
    if(!session.failed()){
        assert(!armed&&!session.is_running());neutral_ring();
        assert(!cyd_dma_stage_block());
    }
    assert(cyd_dma_cooperative_step(nullptr,started,nullptr)==unsigned(R::fault)); // invalid binding refuses
    const auto ms=[]()->unsigned{return unsigned(now/1000);};
    allow_isolation=true;assert(cyd_dma_shutdown_request(ms()));assert(cyd_dma_worker_stop(isolate,ms));
    assert(cyd_dma_shutdown_poll(ms())==unsigned(cyd_dma::ShutdownSupervisor::State::disabled_retained));
    auto before=dma;eof();assert(before==dma);
    std::cout<<"PASS staged window "<<mode<<"; SDK callbacks/clock/SPI/touch simulated\n";
}
