#include "idf_bridge.hpp"
#include <cassert>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <string>
#include <thread>
using namespace cyd_dma;
struct Fixture {
    Session session;
    IdfBridge bridge{session};
    dac_continuous_s handle;
    dac_event_callbacks_t callbacks{};
    void* context=nullptr;
    std::array<std::array<std::uint8_t,256>,4> dma{};
    std::atomic<unsigned> writes{0}, disables{0}, active_write{0}, active_disable{0}, overlaps{0};
    bool isolated=true, disable_error=false, block_write=false, block_disable=false;
    std::mutex mutex;
    std::condition_variable cv;
    bool entered=false, released=false;
    void barrier(){std::unique_lock<std::mutex> g(mutex);entered=true;cv.notify_all();cv.wait(g,[&]{return released;});}
    void wait(){std::unique_lock<std::mutex> g(mutex);cv.wait(g,[&]{return entered;});}
    void release(){std::lock_guard<std::mutex> g(mutex);released=true;cv.notify_all();}
    void eof(unsigned i){dac_event_data_t e{dma[i].data(),256,256};assert(!callbacks.on_convert_done(&handle,&e,context));}
};
static Fixture* f;
static bool check(){return f->isolated;}
esp_err_t dac_continuous_new_channels(const dac_continuous_config_t*,dac_continuous_handle_t* h){*h=&f->handle;return ESP_OK;}
esp_err_t dac_continuous_register_event_callback(dac_continuous_handle_t,const dac_event_callbacks_t* cb,void* ctx){f->callbacks=*cb;f->context=ctx;return ESP_OK;}
esp_err_t dac_continuous_enable(dac_continuous_handle_t){return ESP_OK;}
esp_err_t dac_continuous_start_async_writing(dac_continuous_handle_t){return ESP_OK;}
esp_err_t dac_continuous_disable(dac_continuous_handle_t){++f->disables;++f->active_disable;if(f->active_write)++f->overlaps;if(f->block_disable)f->barrier();--f->active_disable;return f->disable_error?1:ESP_OK;}
esp_err_t dac_continuous_write_asynchronously(dac_continuous_handle_t,std::uint8_t* dst,std::size_t n,const std::uint8_t* src,std::size_t count,std::size_t* loaded){
    assert(n==256&&count==128);++f->writes;++f->active_write;if(f->active_disable)++f->overlaps;
    if(f->block_write)f->barrier();
    for(unsigned i=0;i<count;++i)dst[2*i+1]=src[i];
    *loaded=count;--f->active_write;return ESP_OK;
}
static void start(Fixture& a){f=&a;assert(a.bridge.start(check));for(unsigned i=0;i<8;++i)a.eof(i%4);assert(a.session.primed()&&a.writes==8);}
static bool late(bool error){
    Fixture a;start(a);a.disable_error=error;
    assert(a.bridge.stop(check)==!error&&a.disables==1&&a.session.failed());
    const auto p=a.session.progress();auto before=a.writes.load();
    for(auto& buf:a.dma)buf.fill(0x55);
    for(unsigned i=0;i<20;++i)a.eof(i%4);
    a.callbacks.on_convert_done(&a.handle,nullptr,a.context);
    a.callbacks.on_stop(&a.handle,nullptr,a.context);
    assert(!a.bridge.stop(check)&&!a.bridge.start(check)&&!a.session.arm(true)&&a.disables==1);
    assert(a.session.progress()==p);
    if(a.writes!=before)return false;
    for(auto& buf:a.dma)for(auto byte:buf)assert(byte==0x55);
    return true;
}
static bool busy(){
    Fixture a;start(a);a.block_write=true;
    std::array<std::int16_t,128> pcm{};pcm.fill(24000);
    assert(a.session.push(pcm.data())&&a.session.push(pcm.data())&&a.session.arm(true));
    std::thread callback([&]{a.eof(0);});a.wait();
    const bool result=a.bridge.stop(check);const auto calls=a.disables.load();
    a.release();callback.join();a.block_write=false;
    assert(!a.bridge.stop(check)&&!a.bridge.start(check)&&a.session.failed());
    auto before=a.writes.load();a.eof(1);
    // An already admitted writer can still complete non-neutral data after
    // refusal: this is why independent isolation and lifetime retention matter.
    assert(a.dma[0][1]==Session::encode(24000));
    return !result&&calls==0&&a.disables==0&&a.writes==before&&a.overlaps==0;
}
static bool closing(){
    Fixture a;start(a);a.block_disable=true;bool result=false;
    std::thread worker([&]{result=a.bridge.stop(check);});a.wait();
    const auto before=a.writes.load();a.eof(0);const bool clean=a.writes==before;
    a.release();worker.join();assert(result&&a.disables==1&&a.session.failed());
    return clean&&a.overlaps==0;
}
static void denied(){
    Fixture a;start(a);a.isolated=false;assert(!a.bridge.stop(check)&&a.disables==0);
    auto before=a.writes.load();a.eof(0);assert(a.writes==before+1&&a.session.failed());
    for(unsigned i=0;i<128;++i)assert(a.dma[0][2*i+1]==128);
    a.isolated=true;assert(a.bridge.stop(check));before=a.writes.load();a.eof(1);assert(a.writes==before);
}
static void overlapping(){
    Fixture a;start(a);a.block_write=true;
    std::thread callback([&]{a.eof(0);});a.wait();
    auto before=a.writes.load();a.eof(1);assert(a.writes==before&&a.session.failed());
    a.release();callback.join();a.block_write=false;
    assert(a.bridge.stop(check)&&a.disables==1);a.eof(2);assert(a.writes==before);
}
static void race(){
    Fixture a;start(a);std::atomic<bool> go{false};bool result=false;
    std::thread callback([&]{while(!go.load(std::memory_order_acquire))std::this_thread::yield();a.eof(0);});
    std::thread worker([&]{while(!go.load(std::memory_order_acquire))std::this_thread::yield();result=a.bridge.stop(check);});
    go.store(true,std::memory_order_release);callback.join();worker.join();
    assert(a.disables==(result?1u:0u)&&a.session.failed()&&a.overlaps==0);auto before=a.writes.load();a.eof(1);
    assert(a.writes==before&&!a.bridge.stop(check)&&!a.bridge.start(check));
}
int main(int argc,char** argv){
    assert(argc==2);std::string mode=argv[1];
    if(mode=="late")return late(false)?0:42;
    if(mode=="busy")return busy()?0:42;
    if(mode=="closing")return closing()?0:42;
    assert(mode=="all");assert(late(false)&&late(true)&&busy()&&closing());denied();overlapping();
    for(unsigned i=0;i<500;++i)race();
    std::cout<<"PASS 6 deterministic scenarios and 500 competing callback/stop trials\n";
}
