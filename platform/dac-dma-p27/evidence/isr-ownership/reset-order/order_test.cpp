#include <atomic>
#include <cassert>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <thread>
#include <vector>

using std::atomic_load;
using std::atomic_store;
using esp_err_t = int;
constexpr int ESP_OK=0, ESP_ERR_INVALID_STATE=1, mask_error=2;
struct Handle {
    std::atomic<bool> is_enabled{true}, is_running{true};
    struct { uint32_t chan_mask=1; } cfg;
    int intr_handle=0, pm_lock=0;
};
using dac_continuous_handle_t=Handle*;
#define DAC_NULL_POINTER_CHECK(h) if(!(h)) return ESP_ERR_INVALID_STATE
#define ESP_RETURN_ON_FALSE(x, err, ...) if(!(x)) return err
#define DAC_RTC_ENTER_CRITICAL() ((void)0)
#define DAC_RTC_EXIT_CRITICAL() ((void)0)
struct Periph { void* periph_dev=nullptr; } dev;
static Periph* s_ddp=&dev;
struct Fixture {
    std::mutex allocator, signal;
    std::condition_variable cv;
    bool entered=false, fail=false, contended=false;
    std::atomic<bool> handler_active{false}, masked{false};
    int overlap=0, before_mask=0, channels=0, pm=0, digi=0;
    std::vector<int> ops;
} *f;
static void op(int code) {
    f->ops.push_back(code);
    if(f->handler_active.load()) ++f->overlap;
    if(!f->masked.load()) ++f->before_mask;
}
#define LL(name, code) static void name(void*) {op(code);}
#define LLB(name, code) static void name(void*, bool b) {assert(!b);op(code);}
LL(i2s_ll_tx_reset,1) LL(i2s_ll_tx_reset_dma,2) LL(i2s_ll_tx_reset_fifo,3)
LL(i2s_ll_tx_stop,4) LL(i2s_ll_tx_stop_link,5) LL(i2s_ll_tx_disable_intr,6)
LLB(i2s_ll_enable_dma,7) LLB(i2s_ll_dma_enable_eof_on_fifo_empty,8)
LLB(i2s_ll_dma_enable_auto_write_back,9)
#include "periph.inc"
#include "periph_disable.inc"
static esp_err_t esp_intr_disable(int) {
    if (!f->fail) {
        f->contended=!f->allocator.try_lock();
        if(!f->contended) f->allocator.unlock();
    }
    { std::lock_guard<std::mutex> lk(f->signal); f->entered=true; }
    f->cv.notify_one();
    if(f->fail) return mask_error;
    std::lock_guard<std::mutex> lk(f->allocator);
    f->masked.store(true);
    return ESP_OK;
}
static void dac_ll_digi_enable_dma(bool b) {assert(!b);++f->digi;}
static esp_err_t dac_priv_disable_channel(uint32_t) {++f->channels;return ESP_OK;}
#ifdef CONFIG_PM_ENABLE
static esp_err_t esp_pm_lock_release(int) {++f->pm;return ESP_OK;}
#endif
#include "original.inc"
#define dac_continuous_disable mask_first_disable
#include "candidate.inc"
#undef dac_continuous_disable

int main() {
    unsigned cases=0, overlaps=0, refused=0;
    for(bool corrected:{false,true}) for(bool active:{false,true})
    for(bool fail:{false,true}) for(uint32_t mask:{1u,2u,3u}) {
        Fixture fixture; f=&fixture; f->fail=fail;
        Handle handle; handle.cfg.chan_mask=mask;
        auto disable=corrected?mask_first_disable:dac_continuous_disable;
        int rc=-1;
        if(active) {f->allocator.lock();f->handler_active.store(true);}
        std::thread worker([&]{rc=disable(&handle);});
        {std::unique_lock<std::mutex> lk(f->signal);f->cv.wait(lk,[&]{return f->entered;});}
        // Prior reset/stop operations happen-before the signal. Candidate
        // cannot reset while the modeled shared-dispatch mutex is held.
        if(active) {
            if(!fail) assert(f->contended);
            if(!corrected) {assert(f->overlap==9);++overlaps;}
            f->handler_active.store(false); f->allocator.unlock();
        }
        worker.join();
        assert(!handle.is_enabled.load());
        if(corrected && fail) {
            assert(rc==mask_error && f->ops.empty() && f->channels==0 && f->digi==0 && f->pm==0);
            assert(handle.is_running.load());++refused;
        } else {
            assert(rc==ESP_OK && f->ops==std::vector<int>({1,2,3,4,5,6,7,8,9}));
            assert(f->before_mask==(corrected?0:9));
            assert(f->channels==(mask==3?2:1) && f->digi==1 && !handle.is_running.load());
#ifdef CONFIG_PM_ENABLE
            assert(f->pm==1);
#else
            assert(f->pm==0);
#endif
        }
        if(corrected) assert(f->overlap==0);
        auto size=f->ops.size();
        assert(disable(&handle)==ESP_ERR_INVALID_STATE && f->ops.size()==size);
        assert(disable(nullptr)==ESP_ERR_INVALID_STATE);
        ++cases;
    }
    std::printf("%u cases PASS; %u predecessor active-handler overlaps; %u mask-failure refusals\n",cases,overlaps,refused);
}
