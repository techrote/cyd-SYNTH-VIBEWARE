// Actual staging translation unit and Grimoire core, SDK-shaped callbacks only.
#include "target/main/main.cpp"
#include <cassert>
#include <iostream>
#include <string>
static dac_continuous_s mock_handle;
static dac_event_callbacks_t callbacks{};
static void* context=nullptr;
static unsigned sequence=0, elapsed=0, checks=0;
static std::array<std::array<std::uint8_t,256>,4> dma{};
static bool permit(){return true;}
static bool isolate(){++checks;return true;}
static bool deny(){++checks;return false;}
esp_err_t dac_continuous_new_channels(const dac_continuous_config_t*,dac_continuous_handle_t* h){*h=&mock_handle;return ESP_OK;}
esp_err_t dac_continuous_register_event_callback(dac_continuous_handle_t,const dac_event_callbacks_t* cb,void* ctx){callbacks=*cb;context=ctx;return ESP_OK;}
esp_err_t dac_continuous_enable(dac_continuous_handle_t){return ESP_OK;}
esp_err_t dac_continuous_start_async_writing(dac_continuous_handle_t){return ESP_OK;}
esp_err_t dac_continuous_disable(dac_continuous_handle_t){return ESP_OK;}
esp_err_t dac_continuous_write_asynchronously(dac_continuous_handle_t,std::uint8_t* dst,std::size_t n,const std::uint8_t* src,std::size_t count,std::size_t* loaded){assert(n==256&&count==128);for(unsigned i=0;i<count;++i)dst[2*i+1]=src[i];*loaded=count;return ESP_OK;}
using Input=cyd_dma::FreshIntent::Input;
static bool observe(Input input,cyd_dma::IsolationCheck gate=permit){return cyd_dma_stage_intent(input,cyd_dma_stage_capture(),gate);}
static void eof(bool armed){auto& d=dma[sequence++%4];dac_event_data_t e{d.data(),256,256};callbacks.on_convert_done(&mock_handle,&e,context);elapsed+=5;assert(cyd_dma_stage_lease_poll(elapsed,armed,true)==armed);}
static bool audible(){for(unsigned j=0;j<128;++j)if(dma[(sequence-1)%4][2*j+1]!=128)return true;return false;}
int main(int argc,char** argv){
    assert(argc==2);const std::string mode=argv[1];assert(mode=="running"||mode=="queued"||mode=="denied");
    assert(cyd_dma_worker_start(permit));for(unsigned i=0;i<8;++i)eof(false);
    auto old_stamp=cyd_dma_stage_capture();auto old=session.generation();
    assert(observe(Input::released));assert(cyd_dma_stage_touch(true,120,100,permit));assert(observe(Input::musical_down));
    assert(cyd_dma_stage_block()&&cyd_dma_stage_block());
    if(mode!="queued"){assert(cyd_dma_stage_rearm(old,permit));eof(true);assert(audible());}
    assert(touch.contact());assert(session.queued()>0);
    bool accepted=observe(Input::invalid,mode=="denied"?deny:isolate);
    assert(checks==1&&!touch.contact());
    if(mode=="denied"){
        assert(!accepted&&session.failed()&&!cyd_dma_stage_block());
        assert(!cyd_dma_stage_rearm(old,permit)&&!cyd_dma_stage_lease_poll(elapsed,true,true));
        assert(cyd_dma_worker_stop(permit));std::cout<<"PASS acquisition loss isolation refusal terminal\n";return 0;
    }
    assert(accepted&&!session.failed()&&!session.is_running()&&!session.primed()&&session.generation()!=old);
    assert(!cyd_dma_stage_block()&&!cyd_dma_stage_rearm(old,permit));
    for(unsigned i=0;i<8;++i)eof(false);
    assert(session.primed()&&session.queued()==0);
    for(auto& d:dma)for(unsigned j=0;j<128;++j)assert(d[2*j+1]==128);
    auto token=session.generation();
    assert(cyd_dma_stage_intent(Input::released,old_stamp,permit));assert(observe(Input::held));assert(!cyd_dma_stage_block());
    assert(observe(Input::musical_down));assert(!cyd_dma_stage_block()&&!cyd_dma_stage_rearm(token,permit));
    assert(cyd_dma_stage_touch(false,120,100,permit));assert(observe(Input::released));
    assert(cyd_dma_stage_touch(true,120,100,permit));assert(observe(Input::musical_down));
    assert(cyd_dma_stage_block()&&cyd_dma_stage_block());assert(cyd_dma_stage_rearm(token,permit));eof(true);assert(audible());
    assert(cyd_dma_worker_stop(permit));std::cout<<"PASS "<<mode<<" acquisition loss cancels real contact, drains neutral, rejects old/held intent, fresh PCM restored\n";
}
