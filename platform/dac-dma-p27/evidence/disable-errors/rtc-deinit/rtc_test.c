/* Software-only fault injection; abstract channel IDs, not physical pins. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdatomic.h>
#include <string.h>
typedef int esp_err_t;
typedef unsigned dac_channel_t;
typedef int gpio_num_t;
enum { ESP_OK=0, ESP_ERR_INVALID_ARG=101, ESP_ERR_INVALID_STATE=102,
       SOC_DAC_CHAN_NUM=2 };
#define ESP_RETURN_ON_FALSE(c,e,tag,msg) do { if (!(c)) return (e); } while (0)
#define DAC_NULL_POINTER_CHECK(p) do { if (!(p)) return ESP_ERR_INVALID_ARG; } while (0)
static struct { bool in_use,is_enabled; } s_dac_chan[2];
static const struct { int dac_channel_io_num[2]; } dac_periph_signal={{0,1}};
static int rtc_err[2], intr_err, pm_err, events[32];
static unsigned n, depth;
static void ev(int x) { assert(n<32); events[n++]=x; }
static void enter(void) { assert(depth==0); ++depth; ev(3); }
static void leave(void) { assert(depth==1); --depth; ev(4); }
#define DAC_RTC_ENTER_CRITICAL() enter()
#define DAC_RTC_EXIT_CRITICAL() leave()
static int rtc_gpio_deinit(int i) { assert(depth==0); ev(10+i); return rtc_err[i]; }
static void dac_ll_power_down(unsigned i) { assert(depth==1); ev(20+(int)i); }
#include "low.inc"
typedef struct { atomic_bool is_enabled,is_running; int intr_handle,pm_lock;
                 struct { unsigned chan_mask; } cfg; } Handle;
typedef Handle *dac_continuous_handle_t;
static void dac_dma_periph_disable(void) { ev(1); }
static int esp_intr_disable(int h) { (void)h; ev(2); return intr_err; }
static void dac_ll_digi_enable_dma(bool b) { assert(!b && depth==1); ev(5); }
#ifdef CONFIG_PM_ENABLE
static int esp_pm_lock_release(int h) { (void)h; ev(6); return pm_err; }
#endif
#include "outer.inc"
int main(void) {
    unsigned cases=0;
    for (unsigned mask=1;mask<=3;++mask)
        for (unsigned faults=0;faults<
#ifdef CONFIG_PM_ENABLE
             16
#else
             8
#endif
             ;++faults) {
            Handle h={.is_enabled=true,.is_running=true,.cfg={mask}};
            for(unsigned i=0;i<2;++i) {
                s_dac_chan[i].in_use=true;
                s_dac_chan[i].is_enabled=(mask&(1u<<i))!=0;
                rtc_err[i]=(faults&(1u<<i))?(201+(int)i):0;
            }
            intr_err=(faults&4)?203:0; pm_err=(faults&8)?204:0; n=depth=0;
            int expected=intr_err;
            int order[32]={1,2,3,5,4}; unsigned count=5;
            for(unsigned i=0;i<2;++i) if(mask&(1u<<i)) {
                if(!expected) expected=rtc_err[i];
                order[count++]=10+(int)i; order[count++]=3;
                order[count++]=20+(int)i; order[count++]=4;
            }
#ifdef CONFIG_PM_ENABLE
            order[count++]=6; if(!expected) expected=pm_err;
#endif
            int ret=dac_continuous_disable(&h);
            assert(n==count && !memcmp(events,order,n*sizeof(int)) && depth==0);
            assert(!atomic_load(&h.is_enabled) && !atomic_load(&h.is_running));
            for(unsigned i=0;i<2;++i) assert(s_dac_chan[i].in_use && !s_dac_chan[i].is_enabled);
            assert(dac_continuous_disable(&h)==ESP_ERR_INVALID_STATE && n==count);
            if(ret!=expected) {
                assert(ret==ESP_OK && expected==201);
                puts("negative control: RTC failure hidden by lower function"); return 42;
            }
            ++cases;
        }
    n=0; s_dac_chan[0].in_use=false;
    assert(dac_priv_disable_channel(0)==ESP_ERR_INVALID_STATE && n==0);
    assert(dac_priv_disable_channel(2)==ESP_ERR_INVALID_ARG && n==0);
    assert(dac_continuous_disable(NULL)==ESP_ERR_INVALID_ARG && n==0);
    printf("%u composed error/order cases + 3 entry guards PASS\n",cases);
    return 0;
}
