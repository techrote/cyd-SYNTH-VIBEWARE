#include "shutdown_supervisor.hpp"
#include <cassert>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <iostream>
using namespace cyd_dma;
using State=ShutdownSupervisor::State;
namespace model {
using esp_err_t=int;
constexpr int ESP_OK=0, ESP_ERR_INVALID_STATE=2;
struct Handle {bool is_enabled=false,is_running=false;struct {unsigned chan_mask=2;} cfg;int intr_handle=0,pm_lock=0;};
using dac_continuous_handle_t=Handle*;
static Handle handle;
static unsigned failures=0, count=0, order[8]{}, blocked_stage=0;
static std::mutex m;
static std::condition_variable cv;
static bool entered=false,released=false;
static void mark(unsigned v){
    assert(count<8);order[count++]=v;
    if(v==blocked_stage){std::unique_lock<std::mutex> g(m);entered=true;cv.notify_all();cv.wait(g,[]{return released;});}
}
#define DAC_NULL_POINTER_CHECK(h) do {if(!(h))return 1;}while(0)
#define ESP_RETURN_ON_FALSE(c,e,...) do {if(!(c))return (e);}while(0)
#define atomic_load(p) (*(p))
#define atomic_store(p,v) (*(p)=(v))
#define DAC_RTC_ENTER_CRITICAL() mark(3)
#define DAC_RTC_EXIT_CRITICAL() mark(5)
static void dac_dma_periph_disable(){mark(1);}
static int esp_intr_disable(int){mark(2);return failures&1?11:0;}
static void dac_ll_digi_enable_dma(bool v){assert(!v);mark(4);}
static int dac_priv_disable_channel(unsigned i){assert(i==1);mark(6);return failures&2?12:0;}
#ifdef CONFIG_PM_ENABLE
static int esp_pm_lock_release(int){mark(7);return failures&4?13:0;}
#endif
#include "generated_disable.inc"
#undef atomic_load
#undef atomic_store
}
static dac_continuous_s sdk_handle;
static dac_event_callbacks_t callbacks{};
static void* context=nullptr;
static unsigned calls=0,refills=0;
static std::atomic<unsigned> clock_ms{0};
static bool isolated=true;
static bool check(){return isolated;}
static unsigned now(){return clock_ms.load();}
esp_err_t dac_continuous_new_channels(const dac_continuous_config_t* c,dac_continuous_handle_t* h){assert(c->chan_mask==2);*h=&sdk_handle;return ESP_OK;}
esp_err_t dac_continuous_register_event_callback(dac_continuous_handle_t h,const dac_event_callbacks_t* cb,void* p){assert(h==&sdk_handle);callbacks=*cb;context=p;return ESP_OK;}
esp_err_t dac_continuous_enable(dac_continuous_handle_t h){assert(h==&sdk_handle);model::handle.is_enabled=true;return ESP_OK;}
esp_err_t dac_continuous_start_async_writing(dac_continuous_handle_t h){assert(h==&sdk_handle);model::handle.is_running=true;return ESP_OK;}
esp_err_t dac_continuous_disable(dac_continuous_handle_t h){assert(h==&sdk_handle);++calls;return model::dac_continuous_disable(&model::handle);}
esp_err_t dac_continuous_write_asynchronously(dac_continuous_handle_t h,std::uint8_t* dst,std::size_t n,const std::uint8_t* src,std::size_t count,std::size_t* loaded){assert(h==&sdk_handle&&n==256&&count==128);++refills;for(unsigned i=0;i<count;++i)dst[i*2+1]=src[i];*loaded=count;return ESP_OK;}
static void reset(unsigned failures,unsigned block){model::handle={};model::failures=failures;model::count=0;model::blocked_stage=block;model::entered=model::released=false;calls=refills=0;clock_ms=0;isolated=true;}
static bool failed(unsigned mask){
#ifdef CONFIG_PM_ENABLE
    return mask!=0;
#else
    return (mask&3)!=0;
#endif
}
static void verify_terminal(Session& s,IdfBridge& b,ShutdownSupervisor& q,State expected){
    assert(q.state()==expected&&s.failed()&&calls==1);
    assert(!q.request(now())&&!q.run(b,check,now)&&q.poll(now())==expected);
    assert(!b.start(check)&&!b.stop(check)&&calls==1);
    assert(!s.arm(true));
    // Model a retained callback context, not proof that hardware stops firing.
    std::array<std::uint8_t,256> dma{};dac_event_data_t event{dma.data(),256,256};
    const auto p=s.progress();assert(!callbacks.on_convert_done(&sdk_handle,&event,context));
    assert(refills==1&&s.progress()==p&&s.failed());
    for(unsigned i=0;i<128;++i)assert(dma[i*2+1]==128);
    assert(!model::handle.is_enabled&&!model::handle.is_running);
    unsigned n=6;
#ifdef CONFIG_PM_ENABLE
    n=7;
#endif
    assert(model::count==n);for(unsigned i=0;i<n;++i)assert(model::order[i]==i+1);
}
int main(){
    unsigned cases=0;
    for(unsigned mask=0;mask<8;++mask){
        reset(mask,0);Session s;IdfBridge b(s);assert(b.start(check));ShutdownSupervisor q(s,20);assert(q.request(0));clock_ms=19;
        bool ok=q.run(b,check,now);const bool expect=!failed(mask);
        if(ok!=expect){std::cerr<<"false shutdown disposition mask="<<mask<<"\n";return 42;}
        verify_terminal(s,b,q,expect?State::disabled_retained:State::quarantined);++cases;
    }
    unsigned stages=6;
#ifdef CONFIG_PM_ENABLE
    stages=7;
#endif
    for(unsigned stage=1;stage<=stages;++stage)for(unsigned mask:{0u,7u}){
        reset(mask,stage);Session s;IdfBridge b(s);assert(b.start(check));ShutdownSupervisor q(s,20);assert(q.request(0));bool result=true;
        std::thread worker([&]{result=q.run(b,check,now);});
        {std::unique_lock<std::mutex> g(model::m);model::cv.wait(g,[]{return model::entered;});}
        clock_ms=19;assert(q.poll(now())==State::running);
        clock_ms=20;assert(q.poll(now())==State::quarantined);
        {std::lock_guard<std::mutex> g(model::m);model::released=true;}model::cv.notify_all();worker.join();
        assert(!result);verify_terminal(s,b,q,State::quarantined);++cases;
    }
    std::cout<<"PASS "<<cases<<" composed shutdown cases; terminal quarantine, no retry/rearm, retained callback neutral-only\n";
}
