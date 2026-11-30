// Actual staging translation unit, SDK-shaped callbacks only, no hardware.
#include "target/main/main.cpp"
#include <cassert>
#include <iostream>
#include <string>
static dac_continuous_s mock_handle;
static dac_event_callbacks_t callbacks{};
static void* callback_context=nullptr;
static unsigned calls=0, sequence=0, elapsed=0;
static std::array<std::array<std::uint8_t,256>,4> dma{};
static bool permit(){return true;}
static bool deny(){return false;}
esp_err_t dac_continuous_new_channels(const dac_continuous_config_t*,dac_continuous_handle_t* h){*h=&mock_handle;++calls;return ESP_OK;}
esp_err_t dac_continuous_register_event_callback(dac_continuous_handle_t,const dac_event_callbacks_t* cb,void* ctx){callbacks=*cb;callback_context=ctx;++calls;return ESP_OK;}
esp_err_t dac_continuous_enable(dac_continuous_handle_t){++calls;return ESP_OK;}
esp_err_t dac_continuous_start_async_writing(dac_continuous_handle_t){++calls;return ESP_OK;}
esp_err_t dac_continuous_disable(dac_continuous_handle_t){++calls;return ESP_OK;}
esp_err_t dac_continuous_write_asynchronously(dac_continuous_handle_t,std::uint8_t* dst,std::size_t n,const std::uint8_t* src,std::size_t count,std::size_t* loaded){assert(n==256&&count==128);for(unsigned i=0;i<count;++i)dst[2*i+1]=src[i];*loaded=count;return ESP_OK;}
static void eof(bool armed){auto& d=dma[sequence++%4];dac_event_data_t e{d.data(),256,256};callbacks.on_convert_done(&mock_handle,&e,callback_context);elapsed+=5;assert(cyd_dma_stage_lease_poll(elapsed,armed,true)==armed);}
static bool observe_now(cyd_dma::FreshIntent::Input input,cyd_dma::IsolationCheck isolated){
    return cyd_dma_stage_intent(input,cyd_dma_stage_capture(),isolated);
}
int main(int argc,char** argv){
    using Input=cyd_dma::FreshIntent::Input;
    app_main();assert(calls==0);assert(cyd_dma_worker_start(permit)&&calls==4);
    for(unsigned i=0;i<8;++i)eof(false);
    assert(session.primed());
    if(argc==2){
        const std::string mode=argv[1];
        if(mode=="denied")assert(!cyd_dma_stage_touch(true,10,10,deny));
        else if(mode=="denied-mute")assert(!cyd_dma_stage_mute(deny));
        else if(mode=="invalid")assert(!cyd_dma_stage_touch(true,-1,10,permit));
        else if(mode=="panic")assert(!cyd_dma_stage_touch(true,280,5,permit));
        else return 2;
        assert(session.failed()&&!cyd_dma_stage_block()&&!cyd_dma_stage_rearm(session.generation(),permit));
        assert(cyd_dma_worker_stop(permit)&&calls==5);
        std::cout<<"PASS terminal "<<mode<<"; no rearm\n";return 0;
    }
    assert(argc==1);
    for(unsigned cycle=0;cycle<12;++cycle){
        auto old=session.generation();auto previous_ready=cyd_dma_stage_capture();assert(cyd_dma_stage_mute(permit));
        auto during_drain=cyd_dma_stage_capture();assert(during_drain==0);
        observe_now(Input::released,permit);observe_now(Input::musical_down,permit);
        for(unsigned i=0;i<8;++i)eof(false);
        assert(session.primed()&&session.queued()==0);
        for(auto& d:dma)for(unsigned j=0;j<128;++j)assert(d[2*j+1]==128);
        // Existing staged core gives actual PCM; pre-ready intent must not authorize it.
        assert(cyd_dma_stage_touch(true,120,100,permit));
        assert(!cyd_dma_stage_block()&&session.queued()==0);
        auto token=session.generation();assert(token!=old);
        assert(!cyd_dma_stage_rearm(token,permit));
        // Delayed edges acquired during drain, including a scan straddling
        // ready, cannot authorize. Nor can a ready stamp from an older epoch.
        assert(cyd_dma_stage_capture()!=0);
        assert(cyd_dma_stage_intent(Input::released,during_drain,permit));
        assert(cyd_dma_stage_intent(Input::musical_down,during_drain,permit));
        assert(!cyd_dma_stage_block()&&!cyd_dma_stage_rearm(token,permit));
        assert(cyd_dma_stage_intent(Input::released,previous_ready,permit));
        observe_now(Input::musical_down,permit);
        assert(!cyd_dma_stage_block()&&!cyd_dma_stage_rearm(token,permit));
        observe_now(Input::released,permit);
        assert(cyd_dma_stage_intent(Input::musical_down,previous_ready,permit));
        assert(!cyd_dma_stage_block()&&!cyd_dma_stage_rearm(token,permit));
        observe_now(Input::released,permit);observe_now(Input::invalid,permit);
        observe_now(Input::musical_down,permit);assert(!cyd_dma_stage_rearm(token,permit));
        observe_now(Input::released,permit);observe_now(Input::other_down,permit);
        observe_now(Input::held,permit);assert(!cyd_dma_stage_rearm(token,permit));
        observe_now(Input::released,permit);observe_now(Input::held,permit);
        observe_now(Input::musical_down,permit);assert(!cyd_dma_stage_rearm(token,permit));
        assert(cyd_dma_stage_touch(false,120,100,permit));
        observe_now(Input::released,permit);
        assert(cyd_dma_stage_touch(true,120,100,permit));
        observe_now(Input::musical_down,permit);
        assert(!cyd_dma_stage_rearm(old,permit)&&!cyd_dma_stage_rearm(token,deny));
        assert(!cyd_dma_stage_rearm(token,permit));
        assert(cyd_dma_stage_block()&&cyd_dma_stage_block());
        assert(cyd_dma_stage_rearm(token,permit));assert(!cyd_dma_stage_lease_poll(elapsed,true,true));
        eof(true);assert(!cyd_dma_stage_rearm(token,permit));
        bool audible=false;for(unsigned j=0;j<128;++j)audible|=dma[(sequence-1)%4][2*j+1]!=128;
        assert(audible);
        assert(cyd_dma_stage_touch(false,120,100,permit));
    }
    assert(cyd_dma_stage_mute(permit));for(unsigned i=0;i<8;++i)eof(false);
    observe_now(Input::released,permit);observe_now(Input::musical_down,permit);
    assert(cyd_dma_stage_touch(true,120,100,permit));assert(cyd_dma_stage_block());
    auto abandoned=session.generation();
    // A stale delayed observation revokes prepared intent, forcing a re-drain.
    assert(cyd_dma_stage_intent(Input::released,0,permit));
    assert(!session.primed()&&session.generation()!=abandoned);
    for(unsigned i=0;i<8;++i)eof(false);
    assert(session.queued()==0);
    assert(!cyd_dma_stage_rearm(abandoned,permit));
    // Real musical flush commands must discard prepared PCM, not permanently
    // destroy the single DMA lifetime. A valid new release/down is required.
    assert(cyd_dma_stage_touch(false,120,100,permit));
    const std::array<int,4> controls{0,1,2,3}; // material selectors and orbit stop
    unsigned flushes=0;
    for(int control:controls){
        assert(observe_now(Input::released,permit));
        if(control==3)assert(cyd_dma_stage_touch(true,220,10,permit));
        else assert(cyd_dma_stage_touch(true,120,100,permit));
        assert(observe_now(Input::musical_down,permit));
        assert(cyd_dma_stage_block()&&cyd_dma_stage_block());
        auto previous=session.generation();
        assert(cyd_dma_stage_rearm(previous,permit));eof(true);
        assert(cyd_dma_stage_touch(false,120,100,permit));
        assert(cyd_dma_stage_touch(true,control*64+10,10,permit));
        assert(!session.failed()&&!session.primed()&&session.generation()!=previous);
        if(control<3)assert(engine.snapshot().material==control);
        else assert(!engine.snapshot().auto_on);
        assert(!cyd_dma_stage_block()&&!cyd_dma_stage_rearm(previous,permit));
        auto during=cyd_dma_stage_capture();assert(during==0);
        for(unsigned i=0;i<8;++i)eof(false);
        assert(session.primed()&&session.queued()==0);
        for(auto& d:dma)for(unsigned j=0;j<128;++j)assert(d[2*j+1]==128);
        assert(cyd_dma_stage_intent(Input::released,during,permit));
        assert(observe_now(Input::held,permit));
        assert(!cyd_dma_stage_block()&&!cyd_dma_stage_rearm(session.generation(),permit));
        assert(cyd_dma_stage_touch(false,120,100,permit));
        ++flushes;
        if(control==0){
            // A second tap of the same material, without a pad gesture in
            // between, toggles the real pitch register and flushes again.
            const bool reference=engine.snapshot().reference;
            assert(cyd_dma_stage_touch(true,10,10,permit));
            assert(engine.snapshot().reference!=reference&&!session.failed()&&!session.primed());
            assert(cyd_dma_stage_touch(false,10,10,permit));
            for(unsigned i=0;i<8;++i)eof(false);
            assert(session.primed()&&session.queued()==0);++flushes;
        }
    }
    // Sketch entry also requests a flush. Exit editing before fresh musical intent.
    assert(observe_now(Input::released,permit));
    assert(cyd_dma_stage_touch(true,120,100,permit));
    assert(observe_now(Input::musical_down,permit));
    assert(cyd_dma_stage_block()&&cyd_dma_stage_block());
    assert(cyd_dma_stage_rearm(session.generation(),permit));eof(true);
    assert(cyd_dma_stage_touch(false,120,100,permit));
    assert(cyd_dma_stage_touch(true,180,220,permit));
    assert(!session.failed()&&!session.primed()&&touch.editing());
    assert(cyd_dma_stage_touch(false,180,220,permit));
    for(unsigned i=0;i<8;++i)eof(false);
    assert(cyd_dma_stage_touch(true,180,220,permit));
    assert(cyd_dma_stage_touch(false,180,220,permit));
    assert(!touch.editing()&&session.primed());++flushes;
    assert(observe_now(Input::released,permit));
    assert(cyd_dma_stage_touch(true,120,100,permit));
    assert(observe_now(Input::musical_down,permit));
    assert(cyd_dma_stage_block()&&cyd_dma_stage_block());
    assert(cyd_dma_stage_rearm(session.generation(),permit));eof(true);
    bool audible=false;for(unsigned j=0;j<128;++j)audible|=dma[(sequence-1)%4][2*j+1]!=128;
    assert(audible);
    // Explicit panic while a pad is held is terminal, even with isolation.
    assert(!cyd_dma_stage_touch(true,280,5,permit)&&session.failed());
    assert(!cyd_dma_stage_touch(false,280,5,permit)&&!cyd_dma_stage_rearm(session.generation(),permit));
    assert(!cyd_dma_stage_lease_poll(elapsed,true,true));
    std::cout<<"PASS "<<flushes<<" real musical flush commands, full neutral drains, stale/held rejection, fresh PCM and terminal held-pad panic\n";
    assert(cyd_dma_worker_stop(permit)&&calls==5);
    std::cout<<"PASS inert app_main; 12 real staging-core/model DMA drain/rearm cycles; pre-ready/invalid/other/held/stale/denied rejected; 36 delayed/old capture cases refused, fresh EOF lease and terminal fault\n";
}
