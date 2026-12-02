#include "shutdown_supervisor.hpp"
#include <cassert>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
using namespace cyd_dma;
using State=ShutdownSupervisor::State;
struct Rig {
    Session s; IdfBridge b{s}; ShutdownSupervisor q{s,20};
    dac_continuous_s handle; dac_event_callbacks_t cb{}; void* ctx=nullptr;
    std::array<std::array<std::uint8_t,256>,4> dma{};
    std::atomic<unsigned> clock{0}, writes{0}, disables{0};
    unsigned start_calls=0, fail_at=0, block=0;
    bool isolated=true, fail_disable=false, entered=false, release=false;
    std::mutex m; std::condition_variable cv;
    void stall(){std::unique_lock<std::mutex> l(m);entered=true;cv.notify_all();cv.wait(l,[&]{return release;});}
    void wait(){std::unique_lock<std::mutex> l(m);cv.wait(l,[&]{return entered;});}
    void unblock(){std::lock_guard<std::mutex> l(m);release=true;cv.notify_all();}
    int step(){return ++start_calls==fail_at?1:0;}
    void eof(unsigned i){dac_event_data_t e{dma[i].data(),256,256};assert(!cb.on_convert_done(&handle,&e,ctx));}
    void code(unsigned i,unsigned expected){for(unsigned j=0;j<128;++j)assert(dma[i][2*j+1]==expected);}
    void prime(){for(unsigned i=0;i<8;++i){eof(i%4);code(i%4,128);assert(s.primed()==(i==7));}}
};
static Rig* r;
static bool isolation(){return r->isolated;}
static unsigned now(){return r->clock.load();}
esp_err_t dac_continuous_new_channels(const dac_continuous_config_t*,dac_continuous_handle_t* h){*h=&r->handle;return r->step();}
esp_err_t dac_continuous_register_event_callback(dac_continuous_handle_t,const dac_event_callbacks_t* cb,void* ctx){auto e=r->step();if(!e){r->cb=*cb;r->ctx=ctx;}return e;}
esp_err_t dac_continuous_enable(dac_continuous_handle_t){return r->step();}
esp_err_t dac_continuous_start_async_writing(dac_continuous_handle_t){return r->step();}
esp_err_t dac_continuous_disable(dac_continuous_handle_t){++r->disables;if(r->block==2)r->stall();return r->fail_disable?1:0;}
esp_err_t dac_continuous_write_asynchronously(dac_continuous_handle_t,std::uint8_t* dst,std::size_t n,const std::uint8_t* src,std::size_t count,std::size_t* loaded){
    assert(n==256&&count==128);++r->writes;if(r->block==1)r->stall();
    for(unsigned i=0;i<count;++i)dst[2*i+1]=src[i];
    *loaded=count;return ESP_OK;
}
static void start(Rig& a){r=&a;assert(a.b.start(isolation));}
static void fill(Rig& a,int v){std::array<std::int16_t,128> pcm{};pcm.fill(static_cast<std::int16_t>(v));assert(a.s.push(pcm.data())&&a.s.push(pcm.data()));}
static void terminal(Rig& a,State expected,unsigned disables){
    assert(a.q.state()==expected&&a.s.failed()&&a.disables==disables);
    assert(!a.q.request(now())&&!a.q.run(a.b,isolation,now)&&a.q.poll(now())==expected);
    assert(!a.b.start(isolation)&&!a.s.arm(true)&&a.disables==disables);
}
static bool no_refill(Rig& a){
    auto before=a.writes.load();auto p=a.s.progress();for(auto& b:a.dma)b.fill(0x55);
    for(unsigned i=0;i<4;++i)a.eof(i);
    if(a.writes!=before)return false;
    for(auto& b:a.dma)for(auto v:b)assert(v==0x55);
    assert(a.s.progress()==p);return true;
}
static void musical(){
    Rig a;start(a);a.prime();unsigned eof=8;
    for(unsigned k=0;k<64;++k){int pcm=k%2?24000:-24000;fill(a,pcm);auto token=a.s.generation();assert(a.s.arm_generation(token,true));
        for(unsigned j=0;j<2;++j){auto i=eof++%4;a.eof(i);a.code(i,Session::encode(static_cast<std::int16_t>(pcm)));}
        assert(a.s.fresh_run()&&a.s.request_mute(true));
        for(unsigned j=0;j<8;++j){auto i=eof++%4;a.eof(i);a.code(i,128);assert(a.s.primed()==(j==7));}
        assert(a.s.queued()==0&&a.s.generation()==token+1&&!a.s.failed()&&!a.s.arm_generation(token,true));
    }
    assert(a.writes==648&&a.s.progress()==648&&a.s.running_progress()==128&&a.disables==0);
    std::cout<<"PASS musical: 64 rearm/drain cycles, 648 refills, 128 musical blocks\n";
}
static bool terminal_cases(){
    for(bool error:{false,true}){Rig a;start(a);a.prime();a.fail_disable=error;assert(a.q.request(0));a.clock=19;
        assert(a.q.run(a.b,isolation,now)==!error);terminal(a,error?State::quarantined:State::disabled_retained,1);if(!no_refill(a))return false;}
    for(bool busy:{false,true}){Rig a;start(a);a.prime();a.block=busy?1:2;bool result=true;
        if(busy){fill(a,24000);assert(a.s.arm(true));std::thread cb([&]{a.eof(0);});a.wait();assert(a.q.request(0));
            result=a.q.run(a.b,isolation,now);a.unblock();cb.join();if(result||a.disables!=0)return false;
            a.code(0,Session::encode(24000));terminal(a,State::quarantined,0);
        }else{assert(a.q.request(0));std::thread w([&]{result=a.q.run(a.b,isolation,now);});a.wait();a.clock=20;assert(a.q.poll(now())==State::quarantined);a.unblock();w.join();assert(!result);terminal(a,State::quarantined,1);}
        a.block=0;if(!no_refill(a))return false;
    }
    // Isolation refusal and expired pending request do NOT close callback admission.
    for(bool expired:{false,true}){Rig a;start(a);a.prime();assert(a.q.request(0));if(expired)a.clock=20;else a.isolated=false;
        assert(!a.q.run(a.b,isolation,now));terminal(a,State::quarantined,0);auto before=a.writes.load();a.eof(0);a.code(0,128);assert(a.writes==before+1);}
    // Failure before and after enable: retain context, never rearm. Only stage 4 has known enabled state.
    for(unsigned stage=1;stage<=4;++stage){Rig a;r=&a;a.fail_at=stage;assert(!a.b.start(isolation)&&a.s.failed()&&a.start_calls==stage);assert(a.q.request(0));
        assert(a.q.run(a.b,isolation,now)==(stage==4));terminal(a,stage==4?State::disabled_retained:State::quarantined,stage==4?1:0);
        if(a.ctx&&!no_refill(a))return false;}
    std::cout<<"PASS terminal: 10 cases, including busy/late, denial/expiry, startup failures\n";return true;
}
int main(int argc,char** argv){assert(argc==2);std::string mode=argv[1];if(mode=="musical"){musical();return 0;}assert(mode=="terminal");return terminal_cases()?0:42;}
