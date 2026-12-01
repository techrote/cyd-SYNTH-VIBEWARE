// Exact SDK function bodies against software-only peripheral stand-ins.
#include "shutdown_supervisor.hpp"
#include <cassert>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <iostream>
using namespace cyd_dma;
using State=ShutdownSupervisor::State;
namespace model {
using esp_err_t=int; using dac_channel_t=unsigned; using gpio_num_t=int;
constexpr int ESP_OK=0, ESP_ERR_INVALID_STATE=2, ESP_ERR_INVALID_ARG=3, SOC_DAC_CHAN_NUM=2;
struct Handle {bool is_enabled=false,is_running=false;struct {unsigned chan_mask=2;} cfg;int intr_handle=0,pm_lock=0;};
using dac_continuous_handle_t=Handle*;
static Handle handle;
static struct {bool in_use,is_enabled;} s_dac_chan[2];
static const struct {int dac_channel_io_num[2];} dac_periph_signal={{0,1}};
static unsigned failures=0,depth=0,blocked_stage=0;
static std::array<unsigned,16> order{};
static unsigned count=0;
static std::mutex m;
static std::condition_variable cv;
static bool entered=false,released=false;
static void mark(unsigned v){
    assert(count<order.size());order[count++]=v;
    if(v==blocked_stage){std::unique_lock<std::mutex> g(m);entered=true;cv.notify_all();cv.wait(g,[]{return released;});}
}
static void enter(){assert(depth==0);++depth;mark(3);}
static void leave(){assert(depth==1);--depth;mark(5);}
#define DAC_NULL_POINTER_CHECK(h) do {if(!(h))return ESP_ERR_INVALID_ARG;}while(0)
#define ESP_RETURN_ON_FALSE(c,e,...) do {if(!(c))return (e);}while(0)
#define atomic_load(p) (*(p))
#define atomic_store(p,v) (*(p)=(v))
#define DAC_RTC_ENTER_CRITICAL() enter()
#define DAC_RTC_EXIT_CRITICAL() leave()
static void dac_dma_periph_disable(){mark(1);}
static int esp_intr_disable(int){mark(2);return failures&1?11:0;}
static void dac_ll_digi_enable_dma(bool v){assert(!v&&depth==1);mark(4);}
static int rtc_gpio_deinit(int i){assert(i==1&&depth==0);mark(6);return failures&2?12:0;}
static void dac_ll_power_down(unsigned i){assert(i==1&&depth==1);mark(7);}
#ifdef CONFIG_PM_ENABLE
static int esp_pm_lock_release(int){mark(8);return failures&4?13:0;}
#endif
#include "low.inc"
#include "outer.inc"
#undef atomic_load
#undef atomic_store
}
static dac_continuous_s sdk_handle;
static dac_event_callbacks_t callbacks{};
static void* context=nullptr;
static unsigned calls=0,refills=0;
static int sdk_return=0;
static std::atomic<unsigned> clock_ms{0};
static bool check(){return true;}
static unsigned now(){return clock_ms.load();}
esp_err_t dac_continuous_new_channels(const dac_continuous_config_t* c,dac_continuous_handle_t* h){assert(c->chan_mask==2);*h=&sdk_handle;return ESP_OK;}
esp_err_t dac_continuous_register_event_callback(dac_continuous_handle_t h,const dac_event_callbacks_t* cb,void* p){assert(h==&sdk_handle);callbacks=*cb;context=p;return ESP_OK;}
esp_err_t dac_continuous_enable(dac_continuous_handle_t h){assert(h==&sdk_handle);model::handle.is_enabled=true;model::s_dac_chan[1]={true,true};return ESP_OK;}
esp_err_t dac_continuous_start_async_writing(dac_continuous_handle_t h){assert(h==&sdk_handle);model::handle.is_running=true;return ESP_OK;}
esp_err_t dac_continuous_disable(dac_continuous_handle_t h){assert(h==&sdk_handle);++calls;return sdk_return=model::dac_continuous_disable(&model::handle);}
esp_err_t dac_continuous_write_asynchronously(dac_continuous_handle_t h,std::uint8_t* dst,std::size_t n,const std::uint8_t* src,std::size_t count,std::size_t* loaded){assert(h==&sdk_handle&&n==256&&count==128);++refills;for(unsigned i=0;i<count;++i)dst[i*2+1]=src[i];*loaded=count;return ESP_OK;}
static void reset(unsigned failures,unsigned block){model::handle={};model::s_dac_chan[1]={false,false};model::failures=failures;model::count=model::depth=0;model::blocked_stage=block;model::entered=model::released=false;calls=refills=0;sdk_return=-1;clock_ms=0;}
static int expected_error(unsigned mask){
    if(mask&1)return 11;
    if(mask&2)return 12;
#ifdef CONFIG_PM_ENABLE
    if(mask&4)return 13;
#endif
    return 0;
}
static void verify_terminal(Session& s,IdfBridge& b,ShutdownSupervisor& q,State expected,int err){
    assert(q.state()==expected&&s.failed()&&calls==1&&sdk_return==err);
    assert(!q.request(now())&&!q.run(b,check,now)&&q.poll(now())==expected);
    assert(!b.start(check)&&!b.stop(check)&&calls==1&&!s.arm(true));
    // Late application callback is denied; no write, progress or buffer mutation.
    std::array<std::uint8_t,256> dma;dma.fill(0x55);dac_event_data_t event{dma.data(),256,256};
    const auto p=s.progress();assert(!callbacks.on_convert_done(&sdk_handle,&event,context));
    assert(refills==0&&s.progress()==p&&s.failed());for(auto v:dma)assert(v==0x55);
    assert(!model::handle.is_enabled&&!model::handle.is_running&&model::depth==0);
    assert(model::s_dac_chan[1].in_use&&!model::s_dac_chan[1].is_enabled);
    const std::array<unsigned,10> seq{1,2,3,4,5,6,3,7,5,8};
    unsigned n=9;
#ifdef CONFIG_PM_ENABLE
    n=10;
#endif
    assert(model::count==n);for(unsigned i=0;i<n;++i)assert(model::order[i]==seq[i]);
}
int main(){
    unsigned cases=0;
    for(unsigned mask=0;mask<8;++mask){
        reset(mask,0);Session s;IdfBridge b(s);assert(b.start(check));ShutdownSupervisor q(s,20);assert(q.request(0));clock_ms=19;
        const int err=expected_error(mask);bool ok=q.run(b,check,now);
        if(ok!=(err==0)||sdk_return!=err){std::cerr<<"hidden shutdown error mask="<<mask<<"\n";return 42;}
        verify_terminal(s,b,q,ok?State::disabled_retained:State::quarantined,err);++cases;
    }
    // Actual host stall inside modeled interrupt/RTC/PM operations. Closed
    // callback admission remains effective before and after the late return.
    for(unsigned stage:{2u,6u
#ifdef CONFIG_PM_ENABLE
        ,8u
#endif
    })for(unsigned mask:{0u,7u}){
        reset(mask,stage);Session s;IdfBridge b(s);assert(b.start(check));ShutdownSupervisor q(s,20);assert(q.request(0));bool result=true;
        std::thread worker([&]{result=q.run(b,check,now);});
        {std::unique_lock<std::mutex> g(model::m);model::cv.wait(g,[]{return model::entered;});}
        std::array<std::uint8_t,256> dma;dma.fill(0x55);dac_event_data_t event{dma.data(),256,256};
        assert(!callbacks.on_convert_done(&sdk_handle,&event,context));assert(refills==0);for(auto v:dma)assert(v==0x55);
        clock_ms=20;assert(q.poll(now())==State::quarantined);
        {std::lock_guard<std::mutex> g(model::m);model::released=true;}model::cv.notify_all();worker.join();
        assert(!result);verify_terminal(s,b,q,State::quarantined,expected_error(mask));++cases;
    }
    std::cout<<"PASS "<<cases<<" cumulative cases; first error, retained registration, closed refill admission, late quarantine\n";
}
