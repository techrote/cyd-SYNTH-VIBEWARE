#include "idf_bridge.hpp"
#include <cassert>
#include <iostream>
static dac_continuous_s handle;
static dac_event_callbacks_t callbacks{};
static void* context=nullptr;
static unsigned calls=0,fail_at=0,refills=0;
static bool isolated=true,partial=false;
static cyd_dma::Session* panic_session=nullptr;
static unsigned panic_at=0,checks=0,panic_check=0;
static bool check(){if(++checks==panic_check)panic_session->panic();return isolated;}
static esp_err_t step(){
    ++calls;
    if(calls==panic_at){
        if(calls>=2)callbacks.on_stop(&handle,nullptr,context);
        else panic_session->panic();
    }
    return calls==fail_at?1:ESP_OK;
}
esp_err_t dac_continuous_new_channels(const dac_continuous_config_t* c,dac_continuous_handle_t* h){assert(c->chan_mask==2&&c->desc_num==4&&c->buf_size==256&&c->freq_hz==24000&&c->offset==0);*h=&handle;return step();}
esp_err_t dac_continuous_register_event_callback(dac_continuous_handle_t h,const dac_event_callbacks_t* cb,void* p){assert(h==&handle);callbacks=*cb;context=p;return step();}
esp_err_t dac_continuous_enable(dac_continuous_handle_t h){assert(h==&handle);return step();}
esp_err_t dac_continuous_start_async_writing(dac_continuous_handle_t h){assert(h==&handle);return step();}
esp_err_t dac_continuous_disable(dac_continuous_handle_t h){assert(h==&handle);return step();}
esp_err_t dac_continuous_write_asynchronously(dac_continuous_handle_t h,std::uint8_t* dst,std::size_t n,const std::uint8_t* src,std::size_t count,std::size_t* loaded){assert(h==&handle&&n==256&&count==128);++refills;for(unsigned i=0;i<count;++i)dst[i*2+1]=src[i];*loaded=partial?count-1:count;return ESP_OK;}
int main(){
    using namespace cyd_dma;
    {Session s;IdfBridge b(s);isolated=false;assert(!b.start(check)&&s.failed()&&calls==0);isolated=true;}
    for(unsigned i=1;i<=4;++i){Session s;IdfBridge b(s);calls=0;fail_at=i;assert(!b.start(check)&&s.failed()&&calls==i);assert(!b.start(check)&&calls==i);}
    calls=fail_at=0;Session s;IdfBridge b(s);assert(b.start(check)&&calls==4);
    std::array<std::array<std::uint8_t,256>,4> dma{};
    for(unsigned i=0;i<8;++i){dac_event_data_t e{dma[i%4].data(),256,256};assert(!callbacks.on_convert_done(&handle,&e,context));}
    assert(s.primed()&&refills==8);
    for(auto& d:dma)for(unsigned j=0;j<128;++j)assert(d[j*2+1]==128);
    partial=true;dac_event_data_t e{dma[0].data(),256,256};callbacks.on_convert_done(&handle,&e,context);assert(s.failed());
    isolated=false;assert(!b.stop(check)&&calls==4);isolated=true;assert(b.stop(check)&&calls==5);assert(!b.stop(check)&&calls==5);
    calls=0;partial=false;Session s2;IdfBridge b2(s2);assert(b2.start(check));callbacks.on_stop(&handle,nullptr,context);assert(s2.failed());fail_at=5;assert(!b2.stop(check)&&calls==5);assert(!b2.stop(check)&&calls==5);
    // Panic during a successful SDK transition must prevent the next one.
    fail_at=0;
    for(unsigned i=1;i<=4;++i){
        Session s3;IdfBridge b3(s3);calls=0;panic_session=&s3;panic_at=i;
        assert(!b3.start(check)&&s3.failed());
        if(calls!=i){std::cerr<<"FAIL panic at SDK call "<<i<<": "<<calls<<" calls\n";return 2;}
        assert(!b3.start(check)&&calls==i);
        isolated=false;assert(!b3.stop(check)&&calls==i);isolated=true;
        if(i>=3){assert(b3.stop(check)&&calls==i+1);assert(!b3.stop(check)&&calls==i+1);}
        else assert(!b3.stop(check)&&calls==i);
    }
    panic_at=0;
    for(unsigned i=1;i<=5;++i){
        Session s4;IdfBridge b4(s4);calls=checks=0;panic_session=&s4;panic_check=i;
        assert(!b4.start(check)&&s4.failed()&&calls==i-1);
        assert(!b4.start(check)&&calls==i-1);
        panic_check=0;
        if(i>=4)assert(b4.stop(check)&&calls==i);
        else assert(!b4.stop(check)&&calls==i-1);
    }
    panic_session=nullptr;
    std::cout<<"PASS 4 SDK transition and 5 isolation-check panic cases; isolated cleanup only\n";
    std::cout<<"PASS exact bridge call order; denied gate, 4 startup failures, 8 EOF refills, short write, stop notification, isolation-loss and failed cleanup; no retry\n";
}
