#pragma once
#include "dma_session.hpp"
#include <driver/dac_continuous.h>
#include <esp_attr.h>
#include <sdkconfig.h>
#if !CONFIG_DAC_DMA_AUTO_16BIT_ALIGN
#error "This bridge requires SDK 8-bit to 16-bit alignment"
#endif
#if defined(ESP_PLATFORM)
#define CYD_DMA_ISR_LAMBDA __attribute__((always_inline))
#else
#define CYD_DMA_ISR_LAMBDA
#endif
namespace cyd_dma {
// No board gate implementation here. This is an isolated driver worker, NOT
// a safety controller. A separately powered/default-muted interlock must keep
// output isolated even if this worker, ISR or MCU stops making progress.
using IsolationCheck=bool (*)();
class IdfBridge {
    Session& session_;
    dac_continuous_handle_t handle_=nullptr;
    bool attempted_=false,enabled_=false;
    static bool IRAM_ATTR done(dac_continuous_handle_t h,const dac_event_data_t* e,void* context){
        auto& s=*static_cast<Session*>(context);
        if(!s.begin_callback())return false;
        if(!e){s.panic();s.end_callback();return false;}
        s.eof(e->buf,e->buf_size,e->write_bytes,[h](void* b,std::size_t n,const std::uint8_t* data,std::size_t count) CYD_DMA_ISR_LAMBDA {
            std::size_t loaded=0;
            return dac_continuous_write_asynchronously(h,static_cast<std::uint8_t*>(b),n,data,count,&loaded)==ESP_OK&&loaded==count;
        });s.end_callback();return false;
    }
    static bool IRAM_ATTR stopped(dac_continuous_handle_t,const dac_event_data_t*,void* context){
        static_cast<Session*>(context)->panic();return false;
    }
    bool admit(IsolationCheck isolated){if(isolated&&isolated())return true;session_.panic();return false;}
    // Check after the external predicate as it may itself observe a fault.
    // This is not atomic with the next SDK call; isolation remains mandatory.
    bool admit_start(IsolationCheck isolated){return !session_.failed()&&admit(isolated)&&!session_.failed();}
public:
    explicit IdfBridge(Session& s):session_(s){}
    IdfBridge(const IdfBridge&)=delete;
    // Worker-only, one attempt. Caller independently supervises deadline and
    // external isolation. SDK allocation/lock/wait times are NOT bounded here.
    bool start(IsolationCheck isolated){
        if(attempted_||session_.failed()||!admit_start(isolated))return false;
        attempted_=true;
        dac_continuous_config_t c{};c.chan_mask=DAC_CHANNEL_MASK_CH1;
        c.desc_num=Session::descriptors;c.buf_size=Session::frames*2;
        c.freq_hz=24000;c.offset=0;c.clk_src=DAC_DIGI_CLK_SRC_DEFAULT;c.chan_mode=DAC_CHANNEL_MODE_SIMUL;
        dac_event_callbacks_t callbacks{};callbacks.on_convert_done=done;callbacks.on_stop=stopped;
        if(dac_continuous_new_channels(&c,&handle_)!=ESP_OK||!admit_start(isolated)||
           dac_continuous_register_event_callback(handle_,&callbacks,&session_)!=ESP_OK||!admit_start(isolated)||
           dac_continuous_enable(handle_)!=ESP_OK){session_.panic();return false;}
        enabled_=true;
        if(!admit_start(isolated)||dac_continuous_start_async_writing(handle_)!=ESP_OK||!admit_start(isolated)){
            session_.panic();return false;
        }
        return !session_.failed();
    }
    // Separate worker-side cleanup after independent isolation. Deliberately
    // never call stop_async_writing (v5.4.2 has an unlimited busy wait).
    // Retain handle/session for this lifetime; no automatic delete/rearm.
    bool stop(IsolationCheck isolated){
        session_.panic();
        if(!admit(isolated))return false;
        const bool idle=session_.close_callbacks();
        if(!enabled_)return false;
        enabled_=false; // one attempt even when callback ownership is uncertain
        if(!idle)return false;
        return dac_continuous_disable(handle_)==ESP_OK;
    }
};
}

#undef CYD_DMA_ISR_LAMBDA
