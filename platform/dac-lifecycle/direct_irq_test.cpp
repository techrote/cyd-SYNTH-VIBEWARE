// Host SDK-contract mock. Compile the actual candidate driver, not an ISR model.
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <string>
#include <type_traits>
#define IRAM_ATTR
#ifndef CONFIG_PM_ENABLE
#define CONFIG_PM_ENABLE 0
#endif
#define RTC_IO_PAD_DAC2_REG 0
#define RTC_IO_PDAC2_DAC 0
#define ESP_INTR_FLAG_IRAM 1
using timer_isr_handle_t=void*;
constexpr int ESP_OK=0, TIMER_GROUP_0=0, TIMER_0=0, TIMER_ALARM_EN=1,
    TIMER_PAUSE=0, TIMER_INTR_LEVEL=0, TIMER_COUNT_UP=1, TIMER_AUTORELOAD_EN=1,
    DAC_CHANNEL_2=2;
struct timer_config_t {int alarm_en,counter_en,intr_type,counter_dir,auto_reload,divider;};
static std::string trace;
static char fail=0, fail2=0;
static unsigned status=0, code=0;
static bool locked=false, attached=false, enabled=false;
static void(*handler)(void*)=nullptr;
static void* argument=nullptr;
static int step(char c){trace+=c;return c==fail||c==fail2?-1:ESP_OK;}
static void reset();
static int xPortGetCoreID(){return 1;}
static unsigned apb=80000000u;
static unsigned getApbFrequency(){return apb;}
#if CONFIG_PM_ENABLE
using esp_pm_lock_handle_t=void*;
constexpr int ESP_PM_APB_FREQ_MAX=1;
static bool pmCreated=false,pmHeld=false;
static char pmFail=0,pmFail2=0;
static std::string pmTrace;
static int pmStep(char c){pmTrace+=c;return c==pmFail||c==pmFail2?-1:ESP_OK;}
static int esp_pm_lock_create(int type,int arg,const char*,esp_pm_lock_handle_t* h){
    assert(type==ESP_PM_APB_FREQ_MAX&&arg==0&&!pmCreated);
    const int r=pmStep('C');if(!r){pmCreated=true;*h=&pmCreated;}return r;
}
static int esp_pm_lock_acquire(esp_pm_lock_handle_t h){
    assert(h==&pmCreated&&pmCreated&&!pmHeld);
    const int r=pmStep('A');if(!r)pmHeld=true;return r;
}
static int esp_pm_lock_release(esp_pm_lock_handle_t h){
    assert(h==&pmCreated&&pmCreated&&pmHeld);
    const int r=pmStep('R');if(!r)pmHeld=false;return r;
}
static int esp_pm_lock_delete(esp_pm_lock_handle_t h){
    assert(h==&pmCreated&&pmCreated&&!pmHeld);
    const int r=pmStep('D');if(!r)pmCreated=false;return r;
}
// Explicit fixture reset models reboot between single-use lifecycles.
static void resetPM(){pmCreated=pmHeld=false;pmFail=pmFail2=0;pmTrace.clear();apb=80000000u;}
#endif
static void reset(){
    trace.clear();fail=fail2=0;status=code=0;locked=attached=enabled=false;handler=nullptr;argument=nullptr;
#if CONFIG_PM_ENABLE
    resetPM();
#endif
}
static int timer_init(int,int,timer_config_t* c){assert(c->auto_reload&&c->divider==2);return step('i');}
static int timer_set_counter_value(int,int,int){return step('c');}
static int timer_set_alarm_value(int,int,int v){assert(v==1667);return step('a');}
static int timer_disable_intr(int,int){const int r=step('d');if(!r)enabled=false;return r;}
static int timer_enable_intr(int,int){assert(attached);const int r=step('n');if(!r)enabled=true;return r;}
static int timer_isr_register(int,int,void(*fn)(void*),void* arg,int flags,timer_isr_handle_t* h){
    assert(!enabled&&!attached&&flags==ESP_INTR_FLAG_IRAM);const int r=step('h');
    if(!r){attached=true;handler=fn;argument=arg;*h=&attached;}return r;
}
static int esp_intr_free(timer_isr_handle_t h){assert(attached&&h==&attached);const int r=step('f');if(!r)attached=false;return r;}
static int timer_start(int,int){assert(enabled&&attached);return step('s');}
static int timer_pause(int,int){return step('p');}
static int timer_deinit(int,int){assert(!attached);return step('t');}
static int dac_i2s_disable(){return step('x');}
static int dac_output_disable(int){return step('o');}
static int dac_output_enable(int){return step('e');}
static int timer_spinlock_take(int){assert(!locked);const int r=step('l');if(!r)locked=true;return r;}
static int timer_spinlock_give(int){assert(locked);locked=false;return step('u');}
static unsigned timer_group_get_intr_status_in_isr(int){assert(locked);step('q');return status;}
static void timer_group_clr_intr_status_in_isr(int,int){assert(locked);step('k');status&=~1u;}
static void timer_group_enable_alarm_in_isr(int,int){assert(locked);step('r');}
static void set_code(unsigned v){code=v;step('m');}
#define REG_SET_FIELD(reg,field,value) set_code(value)
#include "esp32_timer_dac.hpp"
using namespace cyd_platform;
static_assert(!std::is_copy_constructible<Esp32TimerDac>::value,"exclusive interrupt handle");
int main(){
    unsigned cases=0;
    {
        reset();ClockSink sink;Esp32TimerDac driver(sink);TimerLifecycle<Esp32TimerDac,ClockSink> life(driver,sink);
        assert(life.start()&&attached&&enabled&&code==128);assert(trace=="icadhxomens");
        trace.clear();status=2;handler(argument);assert(trace=="lqu"&&status==2&&!locked);
        trace.clear();status=3;handler(argument);assert(trace=="lqkmru"&&status==2&&code==128&&!locked);
        int16_t pcm[128];for(auto& v:pcm)v=16384;
        assert(sink.push(pcm)&&sink.push(pcm)&&sink.start());
        trace.clear();status=1;handler(argument);assert(trace=="lqkmru"&&code==160);
        trace.clear();fail='l';status=1;handler(argument);assert(trace=="l"&&status==1&&!locked);fail=0;
        trace.clear();assert(life.stop()&&!attached&&!enabled&&code==128&&trace=="pmodft");
        assert(life.stop()&&!life.start());++cases;
    }
    for(char failure:std::string("dhens")){
        reset();ClockSink sink;Esp32TimerDac driver(sink);TimerLifecycle<Esp32TimerDac,ClockSink> life(driver,sink);
        fail=failure;assert(!life.start()&&!life.live());assert(!attached&&!enabled);
        assert(trace.back()=='t'&&life.cleanup_ok());++cases;
    }
    for(char failure:std::string("ens")){
        reset();ClockSink sink;Esp32TimerDac driver(sink);TimerLifecycle<Esp32TimerDac,ClockSink> life(driver,sink);
        fail=failure;fail2='f';assert(!life.start()&&!life.live()&&!life.cleanup_ok());
        assert(attached&&!enabled&&trace.back()=='f'&&code==128);const auto old=trace;
        assert(!life.stop()&&!life.start()&&trace==old);++cases;
    }
    {
        reset();ClockSink sink;Esp32TimerDac driver(sink);TimerLifecycle<Esp32TimerDac,ClockSink> life(driver,sink);
        assert(life.start());fail='f';trace.clear();assert(!life.stop()&&attached&&!enabled&&!life.cleanup_ok());
        assert(trace=="pmodf");++cases;
    }
    {
        reset();ClockSink sink;Esp32TimerDac driver(sink);TimerLifecycle<Esp32TimerDac,ClockSink> life(driver,sink);
        assert(life.start());fail='d';trace.clear();assert(!life.stop()&&!attached&&!life.cleanup_ok());
        assert(trace=="pmodf");++cases;
    }
#if CONFIG_PM_ENABLE
    struct PMCase {char f1,f2;bool wrongApb,clean,created,held;const char* events;};
    const PMCase startup[]={
        {'C',0,false,true,false,false,"C"},
        {'A',0,false,true,false,false,"CAD"},
        {'A','D',false,false,true,false,"CAD"},
        {0,0,true,true,false,false,"CARD"},
        {'R',0,true,false,true,true,"CAR"},
        {'D',0,true,false,true,false,"CARD"}
    };
    for(const auto& c:startup){
        reset();ClockSink sink;Esp32TimerDac driver(sink);TimerLifecycle<Esp32TimerDac,ClockSink> life(driver,sink);
        pmFail=c.f1;pmFail2=c.f2;if(c.wrongApb)apb=40000000u;
        assert(!life.start()&&!life.live()&&life.cleanup_ok()==c.clean);
        assert(pmTrace==c.events&&pmCreated==c.created&&pmHeld==c.held&&trace.empty());
        assert(life.stop()==c.clean&&!life.start()&&pmTrace==c.events&&trace.empty());++cases;
    }
    for(char failure:std::string("RD")){
        reset();ClockSink sink;Esp32TimerDac driver(sink);TimerLifecycle<Esp32TimerDac,ClockSink> life(driver,sink);
        assert(life.start()&&pmCreated&&pmHeld&&pmTrace=="CA");pmFail=failure;
        assert(!life.stop()&&!life.cleanup_ok()&&!life.live()&&pmCreated&&pmHeld==(failure=='R'));
        const auto old=pmTrace;assert(old==(failure=='R'?"CAR":"CARD"));
        assert(!life.stop()&&!life.start()&&pmTrace==old&&!attached&&!enabled);++cases;
    }
    {
        reset();ClockSink sink;Esp32TimerDac driver(sink);TimerLifecycle<Esp32TimerDac,ClockSink> life(driver,sink);
        assert(life.start()&&pmTrace=="CA"&&pmHeld);assert(life.stop()&&pmTrace=="CARD"&&!pmCreated&&!pmHeld);
        assert(driver.clock_acquire_cleanup_ok()&&life.stop()&&!life.start()&&pmTrace=="CARD");++cases;
    }
#endif
    std::printf("%u direct-handler SDK mock lifecycle cases PASS (PM=%d)\n",cases,CONFIG_PM_ENABLE);
}
