#include <atomic>
#include <cassert>
#include <condition_variable>
#include <cstdint>
#include <iostream>
#include <mutex>
#include <thread>
#define IRAM_ATTR
using esp_err_t=int;
constexpr int ESP_OK=0, ESP_ERR_INVALID_ARG=1, INT_MUX_DISABLED_INTNO=6, ETS_INTERNAL_INTR_SOURCE_OFF=16;
struct shared_vector_desc_t { int disabled=0,source=5; unsigned* statusreg=nullptr; unsigned statusmask=1; void(*isr)(void*)=nullptr; void* arg=nullptr; shared_vector_desc_t* next=nullptr; };
struct vector_desc_t { int cpu=0,source=5,intno=3; shared_vector_desc_t* shared_vec_info=nullptr; };
struct Handle { vector_desc_t* vector_desc; shared_vector_desc_t* shared_vector_desc; };
using intr_handle_t=Handle*;
static std::mutex spinlock, signal_lock;
static std::condition_variable cv;
static bool entered=false,attempted=false,released=false;
static bool watch=false;
static thread_local int core=0;
static unsigned routes=0,reg_masks=0;
static int routed_cpu=-1,routed_source=-1;
static void enter_safe(std::mutex* m){
    if(watch){
        const bool acquired=m->try_lock();
        assert(!acquired); // actual contention in this host lock model
        {std::lock_guard<std::mutex> g(signal_lock);attempted=true;cv.notify_all();}
    }
    m->lock();
}
#define portENTER_CRITICAL_SAFE(p) enter_safe(p)
#define portEXIT_CRITICAL_SAFE(p) (p)->unlock()
#define portENTER_CRITICAL_ISR(p) (p)->lock()
#define portEXIT_CRITICAL_ISR(p) (p)->unlock()
#define ESP_INTR_DISABLE(n) do {assert((n)==3);++reg_masks;} while(0)
static int esp_cpu_get_core_id(){return core;}
static void esp_rom_route_intr_matrix(int cpu,int source,int dest){assert(dest==INT_MUX_DISABLED_INTNO);++routes;routed_cpu=cpu;routed_source=source;}
static void traceISR_ENTER(int){}
static void traceISR_EXIT(){}
static bool os_task_switch_is_pended(int){return false;}
#include "disable.inc"
#include "dispatch.inc"
struct Counter { unsigned calls=0; bool block=false; };
static void callback(void* p){
    auto& c=*static_cast<Counter*>(p);++c.calls;
    if(c.block){std::unique_lock<std::mutex> g(signal_lock);entered=true;cv.notify_all();cv.wait(g,[]{return released;});}
}
static void reset(){routes=reg_masks=0;routed_cpu=routed_source=-1;entered=attempted=released=watch=false;}
int main(){
    unsigned cases=0;
    for(int owner=0;owner<2;++owner)for(int caller=0;caller<2;++caller)
    for(int peer=0;peer<3;++peer)for(int peer_disabled=0;peer_disabled<2;++peer_disabled)
    for(int status_mode=0;status_mode<3;++status_mode){
        reset();core=caller;unsigned status=status_mode==2?1:0;Counter a,b;
        shared_vector_desc_t other{peer_disabled,peer==1?5:7,nullptr,1,callback,&b,nullptr};
        shared_vector_desc_t dac{0,5,status_mode?&status:nullptr,1,callback,&a,peer?&other:nullptr};
        vector_desc_t v{owner,5,3,&dac};Handle h{&v,&dac};
        shared_intr_isr(&v);assert(a.calls==unsigned(status_mode!=1));
        assert(b.calls==unsigned(peer&&!peer_disabled));
        unsigned old_a=a.calls,old_b=b.calls;
        assert(esp_intr_disable(&h)==ESP_OK&&dac.disabled==1&&reg_masks==0);
        bool route=!(peer==1&&!peer_disabled);assert(routes==unsigned(route));
        if(route)assert(routed_cpu==owner&&routed_source==5);
        shared_intr_isr(&v);assert(a.calls==old_a&&b.calls==old_b+unsigned(peer&&!peer_disabled));
        assert(status==unsigned(status_mode==2)); // allocator did not acknowledge peripheral status
        ++cases;
    }
    for(int owner=0;owner<2;++owner)for(int caller=0;caller<2;++caller)for(int internal=0;internal<2;++internal){
        reset();core=caller;vector_desc_t v{owner,internal?-1:5,3,nullptr};Handle h{&v,nullptr};
        bool valid=!internal||owner==caller;
        assert(esp_intr_disable(&h)==(valid?ESP_OK:ESP_ERR_INVALID_ARG));
        assert(routes==unsigned(!internal)&&reg_masks==unsigned(internal&&valid));
        ++cases;
    }
    for(int owner=0;owner<2;++owner){
        reset();core=1-owner;Counter a{0,true},b;
        shared_vector_desc_t other{0,5,nullptr,1,callback,&b,nullptr};
        shared_vector_desc_t dac{0,5,nullptr,1,callback,&a,&other};
        vector_desc_t v{owner,5,3,&dac};Handle h{&v,&dac};
        std::atomic<bool> done{false};watch=true;
        std::thread irq([&]{core=owner;shared_intr_isr(&v);});
        {std::unique_lock<std::mutex> g(signal_lock);cv.wait(g,[]{return entered;});}
        std::thread worker([&]{core=1-owner;assert(esp_intr_disable(&h)==ESP_OK);done.store(true);});
        {std::unique_lock<std::mutex> g(signal_lock);cv.wait(g,[]{return attempted;});assert(!done.load());released=true;cv.notify_all();}
        irq.join();worker.join();assert(done&&dac.disabled&&a.calls==1&&b.calls==1&&routes==0);
        shared_intr_isr(&v);assert(a.calls==1&&b.calls==2);++cases;
    }
    reset();assert(esp_intr_disable(nullptr)==ESP_ERR_INVALID_ARG);++cases;
    assert(cases==83);
    std::cout<<"PASS "<<cases<<" exact-body modeled cases; 2 cross-core callback/disable lock stalls\n";
}
